// Typed wrapper around the compiled sketch. Used by the workers and by the Node tests.

export interface Param {
  name: string;
  value: number;
  min: number;
  max: number;
  step: number;
  label: string;
  /** The comment next to the #define in the sketch. */
  hint: string;
  /** The line in the sketch, with {} for the value. null if each effect sets the value for itself. */
  declaration: string | null;
  /** Applies to every effect. */
  global: boolean;
}

export interface Effect {
  id: string;
  fn: string;
  label: string;
  mode: number;
  /** Written in the sketch but not in the mode switch yet. */
  draft: boolean;
  params: string[];
  palette: boolean;
  text: { value: string; color: string } | null;
}

export interface FirmwareInfo {
  effects: Effect[];
  params: Param[];
  palettes: string[];
  modesAmount: number | null;
  fastled: string;
  build: string;
}

/** What the LED strip shows after one FastLED.show(). */
export interface Picture {
  /** Firmware time at which it became visible, ms. */
  at: number;
  /** RGB bytes with brightness applied, top row first. */
  rgb: Uint8Array<ArrayBuffer>;
  /** 0-255, after FastLED's power limit. */
  brightness: number;
  milliamps: number;
}

/** See firmware/harness.h. */
interface Exports {
  memory: WebAssembly.Memory;
  _initialize(): void;
  sim_init(seed: number): void;
  sim_run(untilMs: number): void;
  sim_now(): number;
  sim_select(mode: number, draft: number): void;
  sim_step_mode(direction: number): void;
  sim_autoplay(on: number, seconds: number): void;
  sim_autoplay_seconds(): number;
  sim_mode(): number;
  sim_draft(): number;
  sim_width(): number;
  sim_height(): number;
  sim_leds(): number;
  sim_param_get(id: number): number;
  sim_param_set(id: number, value: number): void;
  sim_param_reset(id: number): void;
  sim_palette(id: number): void;
  sim_palette_colors(id: number): number;
  sim_text_buffer(): number;
  sim_text(on: number, color: number): void;
}

/** The sketch walks through the text with a byte counter, so a longer one would never end. */
export const MAX_TEXT_BYTES = 250;

/** The firmware stopped itself with a message, see simCrash() in firmware/runtime.cpp. */
class FirmwareCrash extends Error {}

export class Firmware {
  readonly info: FirmwareInfo;
  readonly width: number;
  readonly height: number;
  readonly leds: number;
  readonly autoplaySeconds: number;
  /** Playback position, ms. The firmware itself can be ahead, see advance(). */
  time = 0;
  /** Pictures shown so far. */
  shows = 0;
  picture: Picture;

  private readonly x: Exports;
  private readonly upcoming: Picture[];
  /** Times of the last pictures, ms. */
  private recent: number[] = [];

  private constructor(x: Exports, info: FirmwareInfo, upcoming: Picture[]) {
    this.x = x;
    this.info = info;
    this.upcoming = upcoming;
    this.width = x.sim_width();
    this.height = x.sim_height();
    this.leds = x.sim_leds();
    this.autoplaySeconds = x.sim_autoplay_seconds();
    this.time = x.sim_now();
    this.picture = { at: 0, rgb: new Uint8Array(this.width * this.height * 3), brightness: 0, milliamps: 0 };
  }

  static async create(module: WebAssembly.Module, info: FirmwareInfo, seed = 1, onSerial: (text: string) => void = () => {}) {
    const upcoming: Picture[] = [];
    const decoder = new TextDecoder();
    let x: Exports;
    const copy = (at: number, length: number) => new Uint8Array(x.memory.buffer, at, length).slice();
    const text = (at: number, length: number) => decoder.decode(copy(at, length));

    const imports: Record<string, Record<string, (...args: number[]) => number | void>> = {
      env: {
        frame(at, ms, brightness, milliamps) {
          upcoming.push({ at: ms, rgb: copy(at, x.sim_width() * x.sim_height() * 3), brightness, milliamps });
        },
        crash(at, length) { throw new FirmwareCrash(text(at, length)); },
        serial_write(at, length) { onSerial(text(at, length)); },
      },
      wasi_snapshot_preview1: {
        // printf()
        fd_write(_fd, list, count, written) {
          const view = new DataView(x.memory.buffer);
          let total = 0;
          for (let i = 0; i < count; i++) {
            const length = view.getUint32(list + i * 8 + 4, true);
            onSerial(text(view.getUint32(list + i * 8, true), length));
            total += length;
          }
          view.setUint32(written, total, true);
          return 0;
        },
      },
    };
    // The C++ library refers to more system calls than it ever makes: answer "not supported".
    for (const { module: from, name, kind } of WebAssembly.Module.imports(module)) {
      if (kind === 'function') (imports[from] ??= {})[name] ??= () => 52;
    }

    const instance = await WebAssembly.instantiate(module, imports);
    x = instance.exports as unknown as Exports;
    x._initialize();
    x.sim_init(seed);
    return new Firmware(x, info, upcoming);
  }

  /** Index in info.effects of the running effect. */
  get effect() {
    const draft = this.x.sim_draft();
    const mode = this.x.sim_mode();
    return draft >= 0 ? draft : this.info.effects.findIndex((e) => !e.draft && e.mode === mode);
  }

  /** Pictures per second lately. */
  get rate() {
    const { recent } = this;
    return recent.length < 2 ? 0 : ((recent.length - 1) * 1000) / (recent[recent.length - 1] - recent[0]);
  }

  select(index: number) {
    const effect = this.info.effects[index];
    this.x.sim_select(effect.mode, effect.draft ? index : -1);
    this.upcoming.length = 0;
    this.recent = [];
    this.time = this.x.sim_now();
  }

  /** Next or previous mode with the firmware's own fade. */
  stepMode(direction: 1 | -1) { this.x.sim_step_mode(direction); }
  autoplay(on: boolean, seconds: number) { this.x.sim_autoplay(on ? 1 : 0, seconds); }

  /**
   * Moves playback forward. An effect that calls show() and delay() in a loop draws many pictures before it
   * returns; they are kept and shown when their time comes.
   */
  advance(ms: number) {
    this.time += ms;
    if (this.x.sim_now() < this.time) this.x.sim_run(this.time);
    while (this.upcoming.length && this.upcoming[0].at <= this.time) {
      this.picture = this.upcoming.shift()!;
      this.shows++;
      this.recent = [...this.recent.slice(-24), this.picture.at];
    }
  }

  /** Moves playback to the next picture sent to the strip. */
  advanceToNextPicture(limitMs = 2000) {
    const limit = this.time + limitMs;
    while (!this.upcoming.length && this.x.sim_now() < limit) this.x.sim_run(this.x.sim_now() + 1);
    this.advance(Math.max(0, (this.upcoming[0]?.at ?? limit) - this.time));
  }

  params() { return this.info.params.map((_, id) => this.x.sim_param_get(id)); }
  /** null goes back to the value in the sketch. */
  setParam(name: string, value: number | null) {
    const id = this.info.params.findIndex((p) => p.name === name);
    if (id < 0) return;
    if (value === null) this.x.sim_param_reset(id);
    else this.x.sim_param_set(id, value);
  }

  /** null keeps the palette chosen by the effect. */
  setPalette(name: string | null) { this.x.sim_palette(name === null ? -1 : this.info.palettes.indexOf(name)); }
  /** 16 RGB colors. */
  paletteColors(index: number) {
    const at = this.x.sim_palette_colors(index);
    return new Uint8Array(this.x.memory.buffer, at, 48).slice();
  }

  /** null keeps the text or the color written in the sketch. */
  setText(text: string | null, color: number | null) {
    const bytes = new TextEncoder().encode(text ?? '').slice(0, MAX_TEXT_BYTES);
    const buffer = new Uint8Array(this.x.memory.buffer, this.x.sim_text_buffer(), bytes.length + 1);
    buffer.set(bytes);
    buffer[bytes.length] = 0;
    this.x.sim_text(text === null ? 0 : 1, color ?? -1);
  }
}

/** What went wrong and in which functions of the sketch. */
export function describeCrash(error: unknown) {
  const stack = error instanceof Error ? error.stack ?? '' : '';
  // Chrome and Node write "at drawLetter(unsigned char) (wasm://...)", Firefox "drawLetter(unsigned char)@http...wasm-function[12]".
  const calls = [...stack.matchAll(/^\s*(?:at )?(?:[\w.-]+\.)?([A-Za-z_]\w*)\([^\n]*wasm/gm)].map((m) => m[1])
    .filter((name) => !/^(sim|_)/.test(name));
  const text = error instanceof Error ? error.message : String(error);
  const message = error instanceof FirmwareCrash ? text : `WebAssembly: ${text}`;
  return calls.length ? `${message}\nIn ${calls.map((name) => `${name}()`).join(', called from ')}` : message;
}
