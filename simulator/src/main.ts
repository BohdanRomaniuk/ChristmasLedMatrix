import { changesAsCode, Controls, type Choices } from './controls.ts';
import { $, el } from './dom.ts';
import type { Effect, FirmwareInfo, Param } from './firmware.ts';
import { Player } from './player.ts';
import { Renderer, type View } from './renderer.ts';
import { drawThumbnail, Thumbnails } from './thumbnails.ts';
import type { Frame } from './worker.ts';

const choices: Choices = { params: new Map(), effectParams: new Map(), palette: null, text: null, textColor: null };
const autoplay = { on: false, seconds: 0 };

let info: FirmwareInfo;
let module: WebAssembly.Module;
/** id of the chosen effect; the address bar keeps it, so it survives a reload. */
let wanted = decodeURIComponent(location.hash.slice(1));
/** Index of the effect on screen, -1 until the first frame. */
let current = -1;
let shows = -1;
let paletteColors: Uint8Array[] = [];

const renderer = new Renderer($<HTMLCanvasElement>('matrix'));

const player = new Player({
  ready(message) {
    renderer.setSize(message.width, message.height);
    paletteColors = message.paletteColors;
    $('stat-size').textContent = `${message.width} × ${message.height}, ${message.leds} LEDs`;
    autoplay.seconds ||= message.autoplaySeconds;
    $<HTMLInputElement>('autoplay-seconds').value = String(autoplay.seconds);

    // A fresh firmware knows nothing of what was chosen before.
    for (const [name, { value }] of choices.params) player.send({ type: 'param', name, value });
    player.send({ type: 'palette', name: choices.palette });
    player.send({ type: 'text', text: choices.text, color: choices.textColor });
    player.send({ type: 'select', effect: indexOf(wanted) });
    for (const [name, value] of choices.effectParams) player.send({ type: 'param', name, value });
    player.send({ type: 'autoplay', ...autoplay });
    current = shows = -1;
  },
  frame: showFrame,
  serial(text) {
    const output = $('serial-text');
    output.textContent = (output.textContent + text).slice(-8000);
    $('serial').hidden = false;
    output.scrollTop = output.scrollHeight;
  },
  problem(title, text) { showProblem(title, text, true); },
});

const controls = new Controls(choices, {
  param(param: Param, value: number) {
    if (!param.declaration) choices.effectParams.set(param.name, value);
    else if (value === param.value) choices.params.delete(param.name);
    else choices.params.set(param.name, { value, base: param.value });
    apply(() => player.send({ type: 'param', name: param.name, value }));
  },
  palette(name) {
    choices.palette = name;
    apply(() => player.send({ type: 'palette', name }));
  },
  text(text, color) {
    choices.text = text;
    choices.textColor = color;
    apply(() => player.send({ type: 'text', text, color }));
  },
});

const thumbnails = new Thumbnails(({ effect, rgb, width, height, error }) => {
  const button = effectButton(effect);
  if (!button) return;
  button.classList.toggle('broken', !rgb);
  button.title = error;
  if (rgb) drawThumbnail(button.querySelector('canvas')!, rgb, width, height);
});

const indexOf = (id: string) => info.effects.findIndex((e) => e.id === id);
const effectButton = (index: number) => $('effects').querySelector<HTMLButtonElement>(`button[data-index="${index}"]`);

// ---------- firmware ----------
let latestLoad = 0;
async function load() {
  const ticket = ++latestLoad;
  const response = await fetch('generated/firmware.json', { cache: 'no-store' });
  if (!response.ok) return showProblem('There is no firmware to show yet', 'Waiting for the sketch to compile.', false);
  const newInfo: FirmwareInfo = await response.json();
  const wasm = await fetch(`generated/firmware.wasm?${newInfo.build}`);
  const newModule = await WebAssembly.compile(await wasm.arrayBuffer());
  if (ticket !== latestLoad) return; // the sketch was saved again in the meantime
  info = newInfo;
  module = newModule;

  for (const [name, { base }] of choices.params) {
    // A value edited in the sketch wins over an older change made here.
    if (info.params.find((p) => p.name === name)?.value !== base) choices.params.delete(name);
  }
  if (choices.palette && !info.palettes.includes(choices.palette)) choices.palette = null;
  if (indexOf(wanted) < 0) wanted = info.effects[0].id;
  buildGallery();
  restart();
  thumbnails.start(module, info);
}

function restart() {
  $('problem').hidden = true;
  player.start(module, info);
}

/** Passes a change on. After a crash the change may be the cure, so the firmware starts again with it. */
function apply(send: () => void) {
  if (player.running) send();
  else restart();
  showChanges();
}

function showProblem(title: string, text: string, canRestart: boolean) {
  $('problem-title').textContent = title;
  $('problem-text').textContent = text;
  $('restart').hidden = !canRestart;
  $('problem').hidden = false;
}

// ---------- picture ----------
function showFrame(frame: Frame) {
  if (frame.effect !== current) showEffect(frame.effect);
  controls.sync(frame.params);
  if (frame.shows !== shows) {
    shows = frame.shows;
    renderer.draw(frame.rgb);
    $('stat-current').textContent = `${(frame.milliamps / 1000).toFixed(1)} A`;
    $('stat-brightness').textContent = `${Math.round(frame.brightness / 2.55)}%`;
    $('stat-rate').textContent = `${frame.rate.toFixed(1)} per second`;
  }
  $('stat-time').textContent = `${(frame.time / 1000).toFixed(1)} s`;
}

function showEffect(index: number) {
  const effect = info.effects[index];
  if (!effect) return; // thisMode has no case in the switch
  if (current >= 0) choices.effectParams.clear(); // the firmware has dropped them too
  current = index;
  wanted = effect.id;
  history.replaceState(null, '', `#${encodeURIComponent(effect.id)}`);
  document.title = `${effect.label} – LED Matrix Simulator`;
  $('title').textContent = effect.label;
  $('subtitle').textContent = describe(effect);

  const gallery = $('effects');
  gallery.querySelector('[aria-current]')?.removeAttribute('aria-current');
  const button = effectButton(index)!;
  button.setAttribute('aria-current', 'true');
  // Scroll the gallery only, never the page.
  const above = button.offsetTop - gallery.scrollTop;
  if (above < 0 || above + button.offsetHeight > gallery.clientHeight) gallery.scrollTop = button.offsetTop - gallery.clientHeight / 2;

  controls.build(info, effect, paletteColors);
  showChanges();
}

function describe({ fn, draft, mode }: Effect) {
  if (draft) return `${fn}(), not in the mode list yet`;
  if (info.modesAmount !== null && mode >= info.modesAmount) return `${fn}(), mode ${mode}. The board never gets here: MODES_AMOUNT is ${info.modesAmount}`;
  return `${fn}(), mode ${mode}`;
}

// ---------- gallery ----------
function buildGallery() {
  const oldPictures = new Map([...$('effects').querySelectorAll('button')].map((b) => [b.dataset.id, b.querySelector('canvas')!]));
  const item = (effect: Effect) => {
    const button = el('button', { type: 'button', onclick: () => choose(effect.id) },
      oldPictures.get(effect.id) ?? el('canvas', { width: 45, height: 10 }),
      el('span', {}, effect.label),
      el('span', { className: 'mode' }, effect.draft ? '' : String(effect.mode)));
    button.dataset.id = effect.id;
    button.dataset.index = String(info.effects.indexOf(effect));
    return el('li', {}, button);
  };
  const group = (title: string, effects: Effect[]) => (effects.length ? [el('h2', {}, title), el('ul', {}, ...effects.map(item))] : []);
  $('effects').replaceChildren(
    ...group('In the mode list', info.effects.filter((e) => !e.draft)),
    ...group('Not in the mode list yet', info.effects.filter((e) => e.draft)));
}

function choose(id: string) {
  wanted = id;
  choices.effectParams.clear();
  if (autoplay.on) setAutoplay(false); // a chosen effect stays on screen
  apply(() => player.send({ type: 'select', effect: indexOf(id) }));
}

// ---------- changes ----------
function showChanges() {
  const effect = info.effects[current];
  const code = effect ? changesAsCode(choices, info, effect) : '';
  $('changes').hidden = !code;
  $('changes-text').textContent = code;
}

$('copy').onclick = async () => {
  const code = $('changes-text');
  try {
    await navigator.clipboard.writeText(code.textContent ?? '');
    $('copy').textContent = 'Copied';
    setTimeout(() => { $('copy').textContent = 'Copy'; }, 1500);
  } catch {
    getSelection()?.selectAllChildren(code); // no clipboard access: leave it selected for Ctrl+C
  }
};

$('reset').onclick = () => {
  choices.params.clear();
  choices.effectParams.clear();
  choices.palette = choices.text = choices.textColor = null;
  restart();
};

// ---------- playback ----------
function setPlaying(on: boolean) {
  player.playing = on;
  $('play').textContent = on ? 'Pause' : 'Play';
}

function setAutoplay(on: boolean) {
  autoplay.on = on;
  $<HTMLInputElement>('autoplay').checked = on;
  player.send({ type: 'autoplay', ...autoplay });
}

function stepMode(direction: 1 | -1) {
  if (!player.running) {
    // Nothing to fade from after a crash: go straight to the neighbour.
    const modes = info.effects.filter((e) => !e.draft);
    const at = Math.max(0, modes.findIndex((e) => e.id === wanted));
    return choose(modes[(at + direction + modes.length) % modes.length].id);
  }
  setPlaying(true);
  player.send({ type: 'stepMode', direction });
}

function stepPicture() {
  player.step();
  setPlaying(false);
}

$('play').onclick = () => setPlaying(!player.playing);
$('step').onclick = stepPicture;
$('prev').onclick = () => stepMode(-1);
$('next').onclick = () => stepMode(1);
$('restart').onclick = restart;
$('rate').onchange = () => { player.rate = Number($<HTMLSelectElement>('rate').value); };
$('autoplay').onchange = () => setAutoplay($<HTMLInputElement>('autoplay').checked);
$('autoplay-seconds').onchange = () => {
  const input = $<HTMLInputElement>('autoplay-seconds');
  autoplay.seconds = Math.min(600, Math.max(1, Math.round(input.valueAsNumber || 10)));
  input.value = String(autoplay.seconds);
  setAutoplay(autoplay.on);
};
$('view').onclick = (event) => {
  const button = (event.target as HTMLElement).closest('button');
  if (!button) return;
  renderer.view = button.value as View;
  for (const other of $('view').children) other.ariaPressed = String(other === button);
};
$('led-light').onchange = () => { renderer.ledLight = $<HTMLInputElement>('led-light').checked; };

addEventListener('keydown', (event) => {
  const target = event.target as HTMLElement;
  if (!info || event.ctrlKey || event.metaKey || event.altKey || target.closest('input, select')) return;
  // Space on a button reached with Tab presses that button, as usual.
  if (event.key === ' ' && target.closest('button, summary') && target.matches(':focus-visible')) return;
  const action = {
    ' ': () => setPlaying(!player.playing),
    '.': stepPicture,
    ArrowLeft: () => stepMode(-1),
    ArrowRight: () => stepMode(1),
  }[event.key];
  if (!action) return;
  event.preventDefault();
  action();
});

addEventListener('hashchange', () => {
  const id = decodeURIComponent(location.hash.slice(1));
  if (info && id !== wanted && indexOf(id) >= 0) choose(id);
});

// ---------- rebuilds while the sketch is being edited (dev server only) ----------
if (import.meta.hot) {
  import.meta.hot.on('firmware:built', load);
  import.meta.hot.on('firmware:error', ({ message }: { message: string }) =>
    showProblem('The sketch does not compile', `${message}\n\nStill showing the last version that did.`, false));
}
await load();
import.meta.hot?.send('firmware:status'); // a build may have failed before this page was opened
