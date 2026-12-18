import { changesAsCode, Controls, type Choices } from './controls.ts';
import { $, el } from './dom.ts';
import type { Effect, FirmwareInfo, Param } from './firmware.ts';
import { Player } from './player.ts';
import { Renderer, type View } from './renderer.ts';
import { drawThumbnail, Thumbnails } from './thumbnails.ts';
import type { Frame } from './worker.ts';

const noChoices = (): Choices => ({ params: new Map(), effectParams: new Map(), palette: null, text: null, textColor: null });
const choices = noChoices();
const autoplay = { on: false, seconds: 0 };

/** The sketches in sim.config.mjs, a tab each. */
const sketches: string[] = await (await fetch('generated/sketches.json', { cache: 'no-store' })).json();
/** What the compiler said about each sketch whose last build failed (dev server only). */
const buildErrors = new Map<string, string>();
/** So that going back to a tab needs no compiling. */
const compiled = new Map<string, { build: string; module: WebAssembly.Module }>();
/** The chosen effect and settings of the sketches in the other tabs. */
const others = new Map<string, { wanted: string; choices: Choices; seconds: number }>();
/** The effect pictures in the gallery, for each sketch by effect id. */
const pictures = new Map<string, Map<string, HTMLCanvasElement>>();

let info: FirmwareInfo;
let module: WebAssembly.Module;
/** The sketch on screen and the id of the chosen effect. The address bar keeps both, so they survive a reload. */
let [sketch, wanted] = readAddress();
/** false while a sketch is loading. */
let ready = false;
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

// ---------- sketches ----------
/** "#Frostlight/snowmanScene". An address without a sketch, from before there were tabs, belongs to the first one. */
function readAddress(): [string, string] {
  const [first = '', ...rest] = location.hash.slice(1).split('/').map((part) => decodeURIComponent(part));
  return sketches.includes(first) ? [first, rest.join('/')] : [sketches[0], first];
}

const address = (effectId: string) => `#${encodeURIComponent(sketch)}/${encodeURIComponent(effectId)}`;

function buildTabs() {
  $('sketches').hidden = sketches.length < 2;
  $('sketches').replaceChildren(...sketches.map((name) => {
    const tab = el('button', { type: 'button', onclick: () => openSketch(name) }, name);
    tab.dataset.sketch = name;
    return tab;
  }));
  showTabs();
}

function showTabs() {
  for (const tab of $('sketches').querySelectorAll('button')) {
    const broken = buildErrors.has(tab.dataset.sketch!);
    tab.ariaPressed = String(tab.dataset.sketch === sketch);
    tab.classList.toggle('broken', broken);
    tab.title = broken ? 'Does not compile' : '';
  }
}

/** What was chosen in the sketch on screen stays for when its tab is opened again. */
function openSketch(name: string, effectId = '') {
  if (name === sketch) {
    if (ready && effectId && effectId !== wanted && indexOf(effectId) >= 0) choose(effectId);
    return;
  }
  // Values that belong to one effect go with it: the effect starts again when the tab comes back.
  others.set(sketch, { wanted, choices: { ...choices, params: new Map(choices.params), effectParams: new Map() }, seconds: autoplay.seconds });
  const back = others.get(name);
  Object.assign(choices, back?.choices ?? noChoices());
  sketch = name;
  wanted = effectId || back?.wanted || '';
  autoplay.seconds = back?.seconds ?? 0; // 0 takes AUTOPLAY_PERIOD from the sketch

  ready = false;
  player.stop();
  thumbnails.stop();
  current = shows = -1;
  renderer.clear();
  history.replaceState(null, '', wanted ? address(wanted) : `#${encodeURIComponent(name)}`);
  document.title = `${name} – LED Matrix Simulator`;
  $('title').textContent = 'Loading…';
  $('subtitle').textContent = '';
  $('problem').hidden = true;
  $('effects').replaceChildren();
  $('effect-controls').replaceChildren();
  $('global-controls').replaceChildren();
  $('changes').hidden = true;
  $('serial-text').textContent = '';
  $('serial').hidden = true;
  showTabs();
  load();
}

// ---------- firmware ----------
let latestLoad = 0;
async function load() {
  const ticket = ++latestLoad;
  const name = sketch;
  const folder = `generated/${encodeURIComponent(name)}/`;
  const response = await fetch(`${folder}firmware.json`, { cache: 'no-store' });
  if (ticket !== latestLoad) return; // another tab was opened, or the sketch was saved again, in the meantime
  if (!response.ok) {
    const error = buildErrors.get(name);
    return error === undefined ? showProblem('There is no firmware to show yet', `Waiting for ${name} to compile.`, false) : showCompileError(error);
  }
  const newInfo: FirmwareInfo = await response.json();
  let newModule = compiled.get(name)?.build === newInfo.build ? compiled.get(name)!.module : null;
  if (!newModule) {
    const wasm = await fetch(`${folder}firmware.wasm?${newInfo.build}`);
    newModule = await WebAssembly.compile(await wasm.arrayBuffer());
  }
  if (ticket !== latestLoad) return;
  compiled.set(name, { build: newInfo.build, module: newModule });
  info = newInfo;
  module = newModule;
  ready = true;

  for (const [param, { base }] of choices.params) {
    // A value edited in the sketch wins over an older change made here.
    if (info.params.find((p) => p.name === param)?.value !== base) choices.params.delete(param);
  }
  if (choices.palette && !info.palettes.includes(choices.palette)) choices.palette = null;
  if (indexOf(wanted) < 0) wanted = info.effects[0].id;
  buildGallery();
  restart();
  thumbnails.start(module, info);
  const error = buildErrors.get(name); // the last build failed, so this is the one before it
  if (error !== undefined) showCompileError(error);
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

function showCompileError(message: string) {
  showProblem(`${sketch} does not compile`, ready ? `${message}\n\nStill showing the last version that did.` : message, false);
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
  history.replaceState(null, '', address(effect.id));
  document.title = `${effect.label} – ${sketch} – LED Matrix Simulator`;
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
  const canvases = pictures.get(sketch) ?? new Map<string, HTMLCanvasElement>();
  pictures.set(sketch, canvases);
  const item = (effect: Effect) => {
    const canvas = canvases.get(effect.id) ?? el('canvas', { width: 45, height: 10 });
    canvases.set(effect.id, canvas);
    const button = el('button', { type: 'button', onclick: () => choose(effect.id) },
      canvas,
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
  if (!ready) return;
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
  if (!ready) return;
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
  if (!ready || event.ctrlKey || event.metaKey || event.altKey || target.closest('input, select')) return;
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

addEventListener('hashchange', () => openSketch(...readAddress()));

// ---------- rebuilds while a sketch is being edited (dev server only) ----------
if (import.meta.hot) {
  import.meta.hot.on('firmware:built', ({ sketch: name }: { sketch: string }) => {
    buildErrors.delete(name);
    showTabs();
    if (name === sketch) load();
  });
  import.meta.hot.on('firmware:error', ({ sketch: name, message }: { sketch: string; message: string }) => {
    buildErrors.set(name, message);
    showTabs();
    if (name === sketch) showCompileError(message);
  });
}
buildTabs();
await load();
import.meta.hot?.send('firmware:status'); // a build may have failed before this page was opened
