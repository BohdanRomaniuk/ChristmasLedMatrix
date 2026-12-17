import type { FirmwareInfo } from './firmware.ts';
import { toScreen } from './renderer.ts';
import type { FromWorker, Thumbnail, ToWorker } from './worker.ts';

const HANG_MS = 8000;

/** Runs every effect for a few simulated seconds in the background and reports how it looks. */
export class Thumbnails {
  private readonly onResult: (thumbnail: Pick<Thumbnail, 'effect' | 'width' | 'height' | 'rgb' | 'error'>) => void;
  private worker: Worker | null = null;
  private timer = 0;

  constructor(onResult: Thumbnails['onResult']) {
    this.onResult = onResult;
  }

  start(module: WebAssembly.Module, info: FirmwareInfo, from = 0) {
    this.stop();
    if (from >= info.effects.length) return;

    const worker = new Worker(new URL('./worker.ts', import.meta.url), { type: 'module' });
    this.worker = worker;
    let next = from;
    const watch = () => {
      clearTimeout(this.timer);
      if (next >= info.effects.length) return worker.terminate();
      this.timer = window.setTimeout(() => {
        this.onResult({ effect: next, width: 1, height: 1, rgb: null, error: 'This effect never returns: it is probably in an endless loop.' });
        this.start(module, info, next + 1);
      }, HANG_MS);
    };
    worker.onmessage = ({ data }: MessageEvent<FromWorker>) => {
      if (worker !== this.worker || data.type !== 'thumbnail') return;
      next = data.effect + 1;
      this.onResult(data);
      watch();
    };
    worker.postMessage({ type: 'thumbnails', module, info, from } satisfies ToWorker);
    watch();
  }

  stop() {
    this.worker?.terminate();
    this.worker = null;
    clearTimeout(this.timer);
  }
}

export function drawThumbnail(canvas: HTMLCanvasElement, rgb: Uint8Array, width: number, height: number) {
  canvas.width = width;
  canvas.height = height;
  const ctx = canvas.getContext('2d')!;
  const image = ctx.createImageData(width, height);
  for (let from = 0, to = 0; from < rgb.length; to += 4) {
    image.data[to] = toScreen(rgb[from++]);
    image.data[to + 1] = toScreen(rgb[from++]);
    image.data[to + 2] = toScreen(rgb[from++]);
    image.data[to + 3] = 255;
  }
  ctx.putImageData(image, 0, 0);
}
