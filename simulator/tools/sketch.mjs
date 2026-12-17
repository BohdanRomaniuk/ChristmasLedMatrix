// Turns the .ino files into one C++ file the way the Arduino IDE does, and adds what a live preview
// needs: numeric #defines become variables, text and palettes can be replaced, effects are listed.
// Works on a copy; the sketch on disk is never modified.
import { readdirSync, readFileSync } from 'node:fs';
import path from 'node:path';

const TYPE = String.raw`(?:u?int(?:8|16|32)_t|int|long|short|char|byte|boolean|bool|float|double|CRGB|CHSV)`;
const NUMERIC_DEFINE = /^[ \t]*#define[ \t]+([A-Za-z_]\w*)[ \t]+(-?\d+)[ \t]*(?=\r?$)/gm;

const word = (name, flags = '') => new RegExp(String.raw`\b${name}\b`, flags);
const count = (code, name) => (code.match(word(name, 'g')) ?? []).length;

/** Blanks out comments and string contents but keeps every offset and line break. */
export function blank(source) {
  return source.replace(/\/\/[^\n]*|\/\*[\s\S]*?\*\/|"(?:[^"\\\n]|\\.)*"|'(?:[^'\\\n]|\\.)*'/g, (m) =>
    m[0] === '/' ? m.replace(/[^\r\n]/g, ' ') : m[0] + ' '.repeat(m.length - 2) + m[0]);
}

export function readSketch(dir) {
  const read = (name) => ({ name, text: readFileSync(path.join(dir, name), 'utf8').replace(/^﻿/, '') });
  const names = readdirSync(dir).sort((a, b) => (a < b ? -1 : 1));
  const main = `${path.basename(dir)}.ino`;
  if (!names.includes(main)) throw new Error(`${main} not found in ${dir}`);
  return {
    files: [main, ...names.filter((n) => n.endsWith('.ino') && n !== main)].map(read),
    headers: names.filter((n) => n.endsWith('.h')).map(read),
  };
}

/** Position of the bracket that closes the { or [ at `open`. */
function closing(code, open) {
  const [left, right] = code[open] === '{' ? '{}' : '[]';
  let depth = 0;
  for (let i = open; i < code.length; i++) {
    if (code[i] === left) depth++;
    else if (code[i] === right && --depth === 0) return i;
  }
  return code.length;
}

/** Function definitions at file level. */
function findFunctions(code) {
  const header = /^[ \t]*((?:[A-Za-z_][\w:<>]*[ \t*&]+)+)([A-Za-z_]\w*)[ \t]*\(([^(){};]*)\)\s*\{/gm;
  const functions = [];
  let depth = 0;
  let scanned = 0;
  for (let m; (m = header.exec(code)); ) {
    for (; scanned < m.index; scanned++) {
      if (code[scanned] === '{') depth++;
      else if (code[scanned] === '}') depth--;
    }
    if (depth > 0 || /^(else|return|typedef)\b/.test(m[1])) continue;
    const open = header.lastIndex - 1;
    const end = closing(code, open);
    functions.push({ name: m[2], type: m[1].trim(), args: m[3].trim().replace(/\s+/g, ' '), start: m.index, open, end, body: code.slice(open, end + 1) });
    header.lastIndex = end;
  }
  return functions;
}

/** "fireRoutine" -> "Fire", "blueCyanYellowNoise" -> "Blue cyan yellow noise", "SNOW_DENSE" -> "Snow dense" */
export function prettyName(name) {
  if (name === 'fillString') return 'Text';
  const words = name.replace(/(Routine|Effect)$/, '').replace(/([a-z0-9])([A-Z])/g, '$1 $2').replace(/_/g, ' ').toLowerCase().trim();
  return words ? words[0].toUpperCase() + words.slice(1) : name;
}

function guessRange(value, comment) {
  const range = /від\s+(\d+)\s+до\s+(\d+)/i.exec(comment) ?? /\(\s*(\d+)\s*-\s*(\d+)\s*\)/.exec(comment);
  if (range) return { min: Number(range[1]), max: Number(range[2]) };
  if (value === 0 || value === 1) return { min: 0, max: 1 };
  return { min: 1, max: value <= 255 ? Math.min(255, Math.max(20, value * 4)) : value * 4 };
}

/** Constants and variables that can be changed while the sketch runs. */
function findParams(code, text, config) {
  const defines = [...code.matchAll(NUMERIC_DEFINE)].map((m) => ({ name: m[1], value: Number(m[2]), at: m.index, length: m[0].length }));
  const values = Object.fromEntries(defines.map((d) => [d.name, d.value]));
  const directives = code.split('\n').filter((line) => /^\s*#/.test(line)).join('\n');
  const isFixed = (name) => config.fixedDefines.some((rule) => (typeof rule === 'string' ? rule === name : rule.test(name)));
  const isConstantNeeded = (name) => {
    const use = String.raw`[^\]\n]*\b${name}\b[^\]\n]*`;
    return count(directives, name) > 1 || [ // in #if or in another #define
      String.raw`\b(?!(?:return|else)\b)\w+[ \t*&]+\w+\s*(?:\[[^\]\n]*\]\s*)*\[${use}\]`, // size in "int data[SIZE]"
      String.raw`<[^<>;\n]*\b${name}\b[^<>;\n]*>`, // template argument
      String.raw`\bcase\s+${name}\b`,
    ].some((pattern) => new RegExp(pattern).test(code));
  };

  const withOverrides = (name, param) => {
    for (const [key, override] of Object.entries(config.params[name] ?? {})) {
      const value = typeof override === 'function' ? override(values) : override;
      if (typeof value !== 'number' || Number.isFinite(value)) param[key] = value;
    }
    return param;
  };

  const params = [];
  for (const { name, value, at, length } of defines) {
    if (isFixed(name) || isConstantNeeded(name) || count(code, name) < 2) continue;
    const line = text.slice(at).split(/\r?\n/, 1)[0];
    const hint = /\/\/\s*(.*?)\s*$/.exec(line)?.[1] ?? '';
    params.push(withOverrides(name, {
      name, value, declaration: `#define ${name} {}`, hint, step: 1, label: prettyName(name), ...guessRange(value, hint), at, length,
    }));
  }
  for (const [name, settings] of Object.entries(config.variables)) {
    const m = new RegExp(String.raw`^[ \t]*((?:static\s+)?${TYPE}\s+${name}\s*=)\s*(-?\d+)\s*;`, 'm').exec(code);
    if (m) params.push({ name, value: Number(m[2]), declaration: `${m[1]} {};`, hint: '', step: 1, label: name, ...settings });
  }
  return { params, values };
}

function parseLiteral(literal) {
  try {
    return JSON.parse(literal);
  } catch {
    return literal.slice(1, -1);
  }
}

export function transformSketch({ files, headers }, config) {
  // One text with markers, so compiler messages point at the real files.
  const text = files.map((f) => `#line 1 "${f.name}"\n${f.text}\n`).join('');
  const code = blank(text);
  const allCode = [code, ...headers.map((h) => blank(h.text))].join('\n');
  const lineMarker = (offset) => {
    const marker = code.lastIndexOf('\n#line 1 "', offset) + 1;
    const [, name] = /"([^"]*)"/.exec(text.slice(marker));
    return `#line ${text.slice(marker, offset).split('\n').length - 1} "${name}"`;
  };

  const functions = findFunctions(code);
  const byName = new Map(functions.map((f) => [f.name, f]));
  const dispatcher = byName.get(config.dispatcher);
  if (!dispatcher) throw new Error(`${config.dispatcher}() not found. The simulator reads the list of effects from its switch.`);
  const { params, values } = findParams(code, text, config);

  // `Timer effectTimer(EFFECT_SPEED);` copies the value once, so a change has to be passed on to the timer.
  const timers = [...code.matchAll(/^[ \t]*Timer\s+(\w+)\s*\(\s*(\w+)\s*\)\s*;/gm)]
    .map((m) => ({ timer: m[1], param: m[2] }))
    .filter((t) => params.some((p) => p.name === t.param));

  const textCalls = [...code.matchAll(/\bfillString\s*\(\s*("[^"\n]*")\s*,\s*([^;]+?)\s*\)\s*;/dg)]
    .map((m) => ({ at: m.index, literal: m.indices[1], color: m.indices[2] }));

  const isLocal = (f, name) => new RegExp(String.raw`\b${TYPE}\s+${name}\b`).test(`${f.args};${f.body}`);
  /** Where functions assign a global variable: the positions of the values. */
  const assignmentsTo = (name) => [...code.matchAll(new RegExp(String.raw`\b${name}\s*=\s*([^;=][^;]*);`, 'dg'))]
    .filter((m) => functions.some((f) => m.index > f.open && m.index < f.end && !isLocal(f, name)))
    .map((m) => m.indices[1]);

  // ---------- effects ----------
  const calledFrom = (name, seen = new Set()) => {
    if (seen.has(name) || !byName.has(name)) return seen;
    seen.add(name);
    for (const [, callee] of byName.get(name).body.matchAll(/\b([A-Za-z_]\w*)\s*\(/g)) calledFrom(callee, seen);
    return seen;
  };
  const describe = (fn, mode, at) => {
    const own = [...calledFrom(fn)].map((name) => byName.get(name));
    const uses = (name) => own.some((f) => word(name).test(f.body) && !isLocal(f, name));
    const call = textCalls.find((t) => t.at === at) ?? textCalls.find((t) => own.some((f) => t.at > f.open && t.at < f.end));
    return {
      id: fn, fn, mode, draft: mode < 0, label: config.labels?.[fn] ?? prettyName(fn),
      params: params.filter((p) => !config.globalParams.includes(p.name) &&
        (uses(p.name) || timers.some((t) => t.param === p.name && uses(t.timer)))).map((p) => p.name),
      palette: own.some((f) => /\bcurrentPalette\s*=[^=]/.test(f.body)),
      text: call ? { value: parseLiteral(text.slice(...call.literal)), color: text.slice(...call.color) } : null,
    };
  };

  const effects = [...dispatcher.body.matchAll(/\bcase\s+(\d+)\s*:\s*\{?\s*([A-Za-z_]\w*)\s*\(/g)].map((m) =>
    describe(m[2], Number(m[1]), dispatcher.open + m.index + m[0].lastIndexOf(m[2])));
  if (!effects.length) throw new Error(`No "case 0: effect();" lines found in ${config.dispatcher}()`);

  // Written but not in the switch yet: void, no arguments, and nothing calls it.
  for (const f of functions) {
    if (f.type === 'void' && !f.args && !['setup', 'loop'].includes(f.name) && count(allCode, f.name) === 1) effects.push(describe(f.name, -1, -1));
  }
  // The same function can serve several modes, for example with different texts.
  for (const e of effects) {
    if (effects.filter((other) => other.fn === e.fn).length < 2) continue;
    e.id = `${e.fn}-${e.mode}`;
    e.label = e.text ? `${e.label}: ${e.text.value}` : `${e.label} (${e.mode})`;
  }

  const usedParams = params.filter((p) => config.globalParams.includes(p.name) || effects.some((e) => e.params.includes(p.name)));
  const loadingBlocks = [...code.matchAll(/\bif\s*\(\s*loadingFlag\s*\)\s*\{/g)].map((m) => {
    const open = m.index + m[0].length - 1;
    return code.slice(open, closing(code, open));
  });
  for (const p of usedParams) {
    p.global = config.globalParams.includes(p.name);
    // A variable that effects set for themselves has no single place in the sketch where its value is declared.
    p.assigned = p.at === undefined ? assignmentsTo(p.name) : [];
    if (p.assigned.length) p.declaration = null;
    // Read only while an effect starts, so the effect has to start again to notice a change.
    p.restart = loadingBlocks.some((block) => new RegExp(String.raw`\b${p.name}\b(?!\s*=[^=])`).test(block));
  }

  const palettes = [
    ...[...allCode.matchAll(/^\s*DEFINE_GRADIENT_PALETTE\s*\(\s*(\w+)\s*\)/gm)].map((m) => m[1]),
    ...config.builtinPalettes,
  ];

  // ---------- edits to the copy; none of them moves a line ----------
  const edits = [{ at: dispatcher.open + 1, insert: ' if (simRunDraft()) return;' }];
  const wrap = ([from, to], call) => edits.push({ at: from, insert: call }, { at: to, insert: ')' });
  usedParams.forEach((p, id) => {
    if (p.at !== undefined) edits.push({ at: p.at, remove: p.length, insert: `static int ${p.name} = ${p.value};` });
    for (const value of p.assigned) wrap(value, `simAssign(${id}, `);
  });
  for (const t of textCalls) {
    wrap(t.literal, 'simText(');
    wrap(t.color, 'simTextColor(');
  }
  for (const value of assignmentsTo('currentPalette')) wrap(value, 'simPalette(');
  // leds[i] -> leds[simIndex(leds, i)], except in declarations and where only the address is taken.
  for (const name of new Set([...code.matchAll(/\b(?:CRGB|CHSV)\s+(\w+)\s*\[/g)].map((m) => m[1]))) {
    for (const m of code.matchAll(new RegExp(String.raw`(?<!\b(?:CRGB|CHSV)\s+|[&.>]\s*)\b${name}\s*\[`, 'g'))) {
      const open = m.index + m[0].length - 1;
      wrap([open + 1, closing(code, open)], `simIndex(${name}, `);
    }
  }
  // Like the IDE: declare every function before the first one, so their order does not matter.
  const start = functions[0].start;
  const prototypes = functions.filter((f) => !f.args.includes('=')).map((f) => `${f.type} ${f.name}(${f.args});`);
  edits.push({ at: start, insert: `#include "hooks.h"\n${prototypes.join('\n')}\n${lineMarker(start)}\n` });

  let cpp = text;
  for (const { at, insert, remove = 0 } of edits.sort((a, b) => b.at - a.at)) cpp = cpp.slice(0, at) + insert + cpp.slice(at + remove);
  cpp = `#include <Arduino.h>\n${cpp}\n#line 1 "generated by tools/sketch.mjs"\n${accessors({ params: usedParams, effects, palettes, timers })}\n#include "harness.h"\n`;

  return {
    cpp,
    meta: { effects, palettes, modesAmount: values[config.modesAmount] ?? null, params: usedParams.map(({ at, length, assigned, ...p }) => p) },
  };
}

/** C++ that reaches effects, parameters and palettes by the numbers used on the JavaScript side. */
function accessors({ params, effects, palettes, timers }) {
  const extra = {
    BRIGHTNESS: 'FastLED.setBrightness(value); fadeBrightness = value;',
    CURRENT_LIMIT: 'FastLED.setMaxPowerInVoltsAndMilliamps(5, value);',
  };
  const setter = (p) => [
    `${p.name} = value;`,
    extra[p.name],
    ...timers.filter((t) => t.param === p.name).map((t) => `${t.timer}.setInterval(value);`),
    p.restart && 'loadingFlag = true;',
  ].filter(Boolean).join(' ');
  const cases = (lines) => lines.map((line) => `    ${line}`).join('\n');
  return `
// Parameters that belong to one effect: the sketch sets them anew in each.
static const bool simIsPerEffect[] = {${params.map((p) => p.assigned.length > 0).join(', ')}};
int simDraft = -1;
bool simRunDraft() {
  switch (simDraft) {
${cases(effects.flatMap((e, i) => (e.draft ? [`case ${i}: ${e.fn}(); return true;`] : [])))}
  }
  return false;
}
int simParamGet(int id) {
  switch (id) {
${cases(params.map((p, i) => `case ${i}: return ${p.name};`))}
  }
  return 0;
}
void simParamSet(int id, int value) {
  switch (id) {
${cases(params.map((p, i) => `case ${i}: ${setter(p)} break;`))}
  }
}
CRGBPalette16 simPaletteAt(int id) {
  switch (id) {
${cases(palettes.map((p, i) => `case ${i}: return CRGBPalette16(${p});`))}
  }
  return CRGBPalette16(CRGB::Black);
}`;
}
