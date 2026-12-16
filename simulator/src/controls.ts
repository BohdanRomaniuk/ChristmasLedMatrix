import { $, el } from './dom.ts';
import { MAX_TEXT_BYTES, type Effect, type FirmwareInfo, type Param } from './firmware.ts';
import { toScreen } from './renderer.ts';

/** What differs from the sketch. Survives rebuilds, crashes and restarts. */
export interface Choices {
  /** Values declared once in the sketch: the new one, and the one the sketch had at that moment. */
  params: Map<string, { value: number; base: number }>;
  /** Values each effect sets for itself, such as the noise scale. They last until the effect changes. */
  effectParams: Map<string, number>;
  palette: string | null;
  text: string | null;
  textColor: number | null;
}

interface Events {
  param(param: Param, value: number): void;
  palette(name: string | null): void;
  text(text: string | null, color: number | null): void;
}

// drawLetter() in the sketch gives these two a special meaning.
const RAINBOW_BY_POSITION = 1;
const RAINBOW_BY_LETTER = 2;

/** The settings panel: built from what the current effect actually uses. */
export class Controls {
  private readonly choices: Choices;
  private readonly events: Events;
  private readonly shown: { id: number; show(value: number): void }[] = [];

  constructor(choices: Choices, events: Events) {
    this.choices = choices;
    this.events = events;
  }

  build(info: FirmwareInfo, effect: Effect, paletteColors: Uint8Array[]) {
    this.shown.length = 0;
    const param = (p: Param) => this.param(p, info.params.indexOf(p));
    const own: Node[] = info.params.filter((p) => effect.params.includes(p.name)).map(param);
    if (effect.text) own.unshift(this.text(effect.text.value));
    if (effect.palette) own.push(this.palette(info.palettes, paletteColors));
    if (!own.length) own.push(el('p', {}, 'This effect has no settings of its own.'));
    $('effect-controls').replaceChildren(el('h2', {}, effect.label), ...own);
    $('global-controls').replaceChildren(el('h2', {}, 'All effects'), ...info.params.filter((p) => p.global).map(param));
  }

  /** Follows values that the firmware changes by itself. */
  sync(values: number[]) {
    for (const { id, show } of this.shown) show(values[id]);
  }

  private param(param: Param, index: number) {
    const { name, label, min, max, step } = param;
    const id = `param-${name}`;
    const note = el('small', {}, el('code', {}, name), param.hint ? ` ${param.hint}` : '');

    if (min === 0 && max === 1) {
      const box = el('input', { type: 'checkbox', id, onchange: () => this.events.param(param, Number(box.checked)) });
      this.shown.push({ id: index, show: (value) => { box.checked = value !== 0; } });
      return el('div', { className: 'param' }, el('label', { className: 'check' }, box, label), note);
    }

    const range = el('input', { type: 'range', id, min, max, step });
    const number = el('input', { type: 'number', min, max, step, ariaLabel: label });
    let dragging = false;
    range.onpointerdown = () => { dragging = true; };
    range.onpointerup = range.onpointercancel = () => { dragging = false; };
    range.oninput = () => {
      number.value = range.value;
      this.events.param(param, range.valueAsNumber);
    };
    number.onchange = () => {
      const value = Math.min(max, Math.max(min, Math.round(number.valueAsNumber || 0)));
      number.value = range.value = String(value);
      this.events.param(param, value);
    };
    this.shown.push({
      id: index,
      show: (value) => {
        if (!dragging && document.activeElement !== number) range.value = number.value = String(value);
      },
    });
    return el('div', { className: 'param' }, el('label', { htmlFor: id }, label), number, range, note);
  }

  private text(original: string) {
    const { choices } = this;
    const input = el('input', { type: 'text', id: 'text', placeholder: original, value: choices.text ?? '' });
    const options = [
      ['', 'Color as in the sketch'], [String(RAINBOW_BY_LETTER), 'Rainbow, letter by letter'],
      [String(RAINBOW_BY_POSITION), 'Rainbow, changes while moving'], ['one', 'One color'],
    ];
    const mode = el('select', { ariaLabel: 'Text color' }, ...options.map(([value, label]) => el('option', { value }, label)));
    const color = el('input', { type: 'color', value: '#ffffff', ariaLabel: 'Color' });
    if (choices.textColor !== null) {
      const isRainbow = choices.textColor <= RAINBOW_BY_LETTER;
      mode.value = isRainbow ? String(choices.textColor) : 'one';
      if (!isRainbow) color.value = `#${choices.textColor.toString(16).padStart(6, '0')}`;
    }
    const apply = () => {
      while (new TextEncoder().encode(input.value).length > MAX_TEXT_BYTES) input.value = [...input.value].slice(0, -1).join('');
      color.hidden = mode.value !== 'one';
      const chosen = mode.value === 'one' ? Math.max(RAINBOW_BY_LETTER + 1, parseInt(color.value.slice(1), 16)) : Number(mode.value);
      this.events.text(input.value || null, mode.value === '' ? null : chosen);
    };
    input.oninput = mode.onchange = color.oninput = apply;
    color.hidden = mode.value !== 'one';
    return el('div', { className: 'param' }, el('label', { htmlFor: 'text' }, 'Text'), input, el('div', { className: 'row' }, mode, color));
  }

  private palette(names: string[], colors: Uint8Array[]) {
    const list = el('div', { className: 'palettes' });
    const option = (name: string | null, label: string, stops = '') => {
      const button = el('button', { type: 'button', title: name ?? '', ariaPressed: String(this.choices.palette === name) }, label);
      if (stops) button.prepend(el('i', { style: `background: linear-gradient(90deg, ${stops})` }));
      button.onclick = () => {
        for (const other of list.children) other.ariaPressed = String(other === button);
        this.events.palette(name);
      };
      return button;
    };
    const stops = (rgb: Uint8Array) => Array.from({ length: 16 }, (_, i) => `rgb(${[...rgb.slice(i * 3, i * 3 + 3)].map(toScreen).join(' ')})`).join(', ');
    list.append(option(null, 'Chosen by the effect'), ...names.map((name, i) =>
      option(name, name.replace(/(Palette|Colors_p)$/, '').replace(/([a-z0-9])([A-Z])/g, '$1 $2').toLowerCase(), stops(colors[i]))));
    return el('div', { className: 'param' }, el('h3', {}, 'Palette'), list);
  }
}

/** The changes written as code, ready to go into the sketch. */
export function changesAsCode(choices: Choices, info: FirmwareInfo, effect: Effect) {
  const declaration = (name: string) => info.params.find((p) => p.name === name)?.declaration ?? '';
  const lines = [...choices.params].map(([name, { value }]) => declaration(name).replace('{}', String(value)));
  for (const [name, value] of choices.effectParams) lines.push(`${name} = ${value};  // ${effect.fn}()`);
  if (choices.palette && effect.palette) lines.push(`currentPalette = ${choices.palette};  // ${effect.fn}()`);
  if (effect.text && (choices.text !== null || choices.textColor !== null)) {
    const { textColor } = choices;
    const color = textColor === null ? effect.text.color : textColor <= RAINBOW_BY_LETTER ? textColor : `0x${textColor.toString(16).padStart(6, '0')}`;
    lines.push(`fillString(${JSON.stringify(choices.text ?? effect.text.value)}, ${color});`);
  }
  return lines.join('\n');
}
