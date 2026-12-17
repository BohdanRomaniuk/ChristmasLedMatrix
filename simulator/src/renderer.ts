export type View = 'leds' | 'diffuser' | 'pixels';

const MAX_CELL = 48; // CSS pixels per LED
const MAX_HEIGHT = 0.42; // of the window

/** The screen value that looks as bright as an LED driven with `value` (0-255). LEDs are linear, screens are not. */
export const toScreen = (value: number) => Math.round(255 * (value / 255) ** (1 / 2.2));

const layer = (width = 1, height = 1) => {
  const canvas = document.createElement('canvas');
  canvas.width = width;
  canvas.height = height;
  return canvas.getContext('2d')!;
};

/** Draws the matrix. The frame is one tiny image that gets scaled up, so the LED count hardly matters. */
export class Renderer {
  private readonly canvas: HTMLCanvasElement;
  private readonly ctx: CanvasRenderingContext2D;
  /** One pixel per LED, plus a black border for the light to fade into. */
  private readonly small = layer();
  private readonly lit = layer();
  private readonly dots = layer();
  private image = new ImageData(1, 1);
  private rgb: Uint8Array | null = null;
  private cols = 0;
  private rows = 0;
  private currentView: View = 'leds';
  private isLinear = true;

  constructor(canvas: HTMLCanvasElement) {
    this.canvas = canvas;
    this.ctx = canvas.getContext('2d')!;
    new ResizeObserver(() => this.layout()).observe(canvas.parentElement!);
    addEventListener('resize', () => this.layout());
  }

  set view(view: View) {
    this.currentView = view;
    this.redraw();
  }

  /** false shows the raw values the firmware wrote. */
  set ledLight(on: boolean) {
    this.isLinear = on;
    this.redraw();
  }

  setSize(cols: number, rows: number) {
    this.cols = cols;
    this.rows = rows;
    this.small.canvas.width = cols + 2;
    this.small.canvas.height = rows + 2;
    this.small.fillRect(0, 0, cols + 2, rows + 2);
    this.image = new ImageData(cols, rows);
    this.rgb = null;
    this.canvas.width = 0; // the same size could belong to a different grid
    this.layout();
  }

  draw(rgb: Uint8Array) {
    this.rgb = rgb;
    this.redraw();
  }

  /** Every LED off. */
  clear() {
    if (this.cols) this.draw(new Uint8Array(this.cols * this.rows * 3));
  }

  private layout() {
    if (!this.cols) return;
    const cols = this.cols + 2;
    const rows = this.rows + 2;
    const dpr = window.devicePixelRatio || 1;
    const fit = Math.min(this.canvas.parentElement!.clientWidth / cols, (window.innerHeight * MAX_HEIGHT) / rows, MAX_CELL);
    const cell = Math.max(1, Math.floor(fit * dpr)); // whole device pixels keep the grid even
    const [width, height] = [cols * cell, rows * cell];
    if (this.canvas.width !== width || this.canvas.height !== height) {
      for (const { canvas } of [this.ctx, this.lit, this.dots]) {
        canvas.width = width;
        canvas.height = height;
      }
      this.canvas.style.width = `${width / dpr}px`;
      this.canvas.style.height = `${height / dpr}px`;

      const led = layer(cell, cell);
      const light = led.createRadialGradient(cell / 2, cell / 2, 0, cell / 2, cell / 2, cell * 0.44);
      light.addColorStop(0, '#fff');
      light.addColorStop(0.7, '#fff');
      light.addColorStop(1, 'transparent');
      led.fillStyle = light;
      led.fillRect(0, 0, cell, cell);
      this.dots.fillStyle = this.dots.createPattern(led.canvas, 'repeat')!;
      this.dots.fillRect(cell, cell, this.cols * cell, this.rows * cell);
    }
    this.redraw();
  }

  private redraw() {
    if (!this.rgb) return;
    const out = this.image.data;
    for (let from = 0, to = 0; from < this.rgb.length; to += 4) {
      for (let channel = 0; channel < 3; channel++) {
        const value = this.rgb[from++];
        out[to + channel] = this.isLinear ? screenValues[value] : value;
      }
      out[to + 3] = 255;
    }
    this.small.putImageData(this.image, 1, 1);

    const { ctx, lit } = this;
    const { width, height } = this.canvas;
    const enlarge = (target: CanvasRenderingContext2D, smooth: boolean) => {
      target.imageSmoothingEnabled = smooth;
      target.drawImage(this.small.canvas, 0, 0, width, height);
    };
    ctx.globalCompositeOperation = 'source-over';
    ctx.globalAlpha = 1;
    if (this.currentView !== 'leds') return enlarge(ctx, this.currentView === 'diffuser');

    lit.globalCompositeOperation = 'copy';
    enlarge(lit, false);
    lit.globalCompositeOperation = 'destination-in';
    lit.drawImage(this.dots.canvas, 0, 0);

    ctx.fillStyle = '#000';
    ctx.fillRect(0, 0, width, height);
    ctx.globalAlpha = 0.3; // light falling on the board between the LEDs
    enlarge(ctx, true);
    // "lighten" keeps the brighter of two values, so the LEDs themselves have exactly their own color.
    ctx.globalCompositeOperation = 'lighten';
    ctx.globalAlpha = 0.09; // LEDs that are off stay faintly visible
    ctx.drawImage(this.dots.canvas, 0, 0);
    ctx.globalAlpha = 1;
    ctx.drawImage(lit.canvas, 0, 0);
  }
}

const screenValues = Array.from({ length: 256 }, (_, value) => toScreen(value));
