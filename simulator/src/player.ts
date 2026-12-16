import type { FirmwareInfo } from './firmware.ts';
import type { Frame, FromWorker, Ready, ToWorker } from './worker.ts';

const HANG_MS = 4000;

interface Events {
  ready(message: Ready): void;
  frame(message: Frame): void;
  serial(text: string): void;
  problem(title: string, text: string): void;
}

/** Plays the firmware in a worker. When it crashes or hangs, the worker goes and the page stays. */
export class Player {
  playing = true;
  rate = 1;

  private readonly events: Events;
  private worker: Worker | null = null;
  private onePicture = false;
  private hangTimer = 0;
  private nextTick = 0;
  private lastTick = 0;

  constructor(events: Events) {
    this.events = events;
  }

  /** false after a crash, until start() is called again. */
  get running() { return this.worker !== null; }

  start(module: WebAssembly.Module, info: FirmwareInfo) {
    this.stop();
    const worker = new Worker(new URL('./worker.ts', import.meta.url), { type: 'module' });
    worker.onmessage = ({ data }: MessageEvent<FromWorker>) => {
      if (worker === this.worker) this.receive(data);
    };
    worker.onerror = (event) => this.fail('The simulator could not start', event.message);
    this.worker = worker;
    this.send({ type: 'start', module, info, seed: 1 + Math.floor(Math.random() * 0x7ffffffe) });
    this.expectReply();
  }

  stop() {
    clearTimeout(this.hangTimer);
    cancelAnimationFrame(this.nextTick);
    this.worker?.terminate();
    this.worker = null;
  }

  send(message: ToWorker) { this.worker?.postMessage(message); }

  /** Pauses and moves on to the next picture sent to the LEDs. */
  step() {
    this.playing = false;
    this.onePicture = true;
  }

  private receive(message: FromWorker) {
    switch (message.type) {
      case 'ready':
        this.events.ready(message);
        this.lastTick = performance.now();
        this.scheduleTick();
        break;
      case 'frame':
        this.events.frame(message);
        this.scheduleTick();
        break;
      case 'serial':
        this.events.serial(message.text);
        break;
      case 'crash':
        this.fail('The firmware crashed', message.message);
        break;
    }
  }

  // The next request goes out only after the previous one was answered, so nothing piles up.
  private scheduleTick() {
    clearTimeout(this.hangTimer);
    this.nextTick = requestAnimationFrame((now) => {
      const elapsed = Math.min(100, Math.max(0, now - this.lastTick));
      this.lastTick = now;
      this.send({ type: 'tick', ms: this.playing ? elapsed * this.rate : 0, onePicture: this.onePicture });
      this.onePicture = false;
      this.expectReply();
    });
  }

  private expectReply() {
    clearTimeout(this.hangTimer);
    this.hangTimer = window.setTimeout(() => this.fail('The firmware stopped responding',
      `The effect has not returned for ${HANG_MS / 1000} seconds. It is probably in an endless loop; on the ESP32 the watchdog would restart the board.`), HANG_MS);
  }

  private fail(title: string, text: string) {
    this.stop();
    this.events.problem(title, text);
  }
}
