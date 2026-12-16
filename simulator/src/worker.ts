// Runs the firmware away from the page, so an endless loop in an effect cannot freeze the tab.
import { describeCrash, Firmware, type FirmwareInfo } from './firmware.ts';

export type ToWorker =
  | { type: 'start'; module: WebAssembly.Module; info: FirmwareInfo; seed: number }
  | { type: 'thumbnails'; module: WebAssembly.Module; info: FirmwareInfo; from: number }
  | { type: 'tick'; ms: number; onePicture: boolean }
  | { type: 'select'; effect: number }
  | { type: 'stepMode'; direction: 1 | -1 }
  | { type: 'autoplay'; on: boolean; seconds: number }
  | { type: 'param'; name: string; value: number | null }
  | { type: 'palette'; name: string | null }
  | { type: 'text'; text: string | null; color: number | null };

export interface Ready {
  type: 'ready';
  width: number;
  height: number;
  leds: number;
  autoplaySeconds: number;
  /** 16 RGB colors for each of info.palettes. */
  paletteColors: Uint8Array[];
}

export interface Frame {
  type: 'frame';
  rgb: Uint8Array<ArrayBuffer>;
  /** Number of the picture: unchanged while the same one is shown. */
  shows: number;
  effect: number;
  params: number[];
  time: number;
  rate: number;
  brightness: number;
  milliamps: number;
}

export interface Thumbnail {
  type: 'thumbnail';
  effect: number;
  width: number;
  height: number;
  /** null if the effect crashed. */
  rgb: Uint8Array<ArrayBuffer> | null;
  error: string;
}

export type FromWorker = Ready | Frame | Thumbnail | { type: 'serial'; text: string } | { type: 'crash'; message: string };

const scope = self as unknown as { postMessage(message: FromWorker): void; onmessage: unknown };
const send = (message: FromWorker) => scope.postMessage(message);

let firmware: Firmware | null = null;

async function makeThumbnails(module: WebAssembly.Module, info: FirmwareInfo, from: number) {
  for (let effect = from; effect < info.effects.length; effect++) {
    // A new instance each time, so one crash does not spoil the next picture.
    const fw = await Firmware.create(module, info, 7);
    const { width, height } = fw;
    try {
      fw.select(effect);
      fw.advance(info.effects[effect].text ? 4200 : 3000); // the text needs longer to scroll in
      // Sparse effects: wait for a moment when there is something to see.
      const litEnough = () => fw.picture.rgb.filter((value) => value > 40).length > fw.leds * 0.04;
      for (let i = 0; i < 30 && !litEnough(); i++) fw.advance(500);
      send({ type: 'thumbnail', effect, width, height, rgb: fw.picture.rgb, error: '' });
    } catch (error) {
      send({ type: 'thumbnail', effect, width, height, rgb: null, error: describeCrash(error) });
    }
  }
}

async function handle(message: ToWorker) {
  if (message.type === 'thumbnails') return makeThumbnails(message.module, message.info, message.from);
  if (message.type === 'start') {
    const fw = await Firmware.create(message.module, message.info, message.seed, (text) => send({ type: 'serial', text }));
    firmware = fw;
    const { width, height, leds, autoplaySeconds } = fw;
    return send({ type: 'ready', width, height, leds, autoplaySeconds, paletteColors: fw.info.palettes.map((_, i) => fw.paletteColors(i)) });
  }
  if (!firmware) return;
  switch (message.type) {
    case 'tick': {
      if (message.onePicture) firmware.advanceToNextPicture();
      else firmware.advance(message.ms);
      const { picture, shows, effect, time, rate } = firmware;
      const { rgb, brightness, milliamps } = picture;
      return send({ type: 'frame', rgb, shows, effect, params: firmware.params(), time, rate, brightness, milliamps });
    }
    case 'select': return firmware.select(message.effect);
    case 'stepMode': return firmware.stepMode(message.direction);
    case 'autoplay': return firmware.autoplay(message.on, message.seconds);
    case 'param': return firmware.setParam(message.name, message.value);
    case 'palette': return firmware.setPalette(message.name);
    case 'text': return firmware.setText(message.text, message.color);
  }
}

// Starting is asynchronous, and the messages sent right after it have to wait their turn.
let queue = Promise.resolve();
scope.onmessage = (event: MessageEvent<ToWorker>) => {
  queue = queue.then(() => handle(event.data)).catch((error) => {
    firmware = null;
    send({ type: 'crash', message: describeCrash(error) });
  });
};
