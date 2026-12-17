// Runs the sketches without a browser: every effect for a simulated minute, then the simulator's own features.
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import path from 'node:path';
import { test } from 'node:test';
import config from '../sim.config.mjs';
import { describeCrash, Firmware } from '../src/firmware.ts';
import { buildFirmware, outDir, sketches } from '../tools/build-firmware.mjs';
import { blank, transformSketch } from '../tools/sketch.mjs';

// Compiled together with the sketch. Nothing calls these functions, so they show up as drafts.
const testEffects = `#define TEST_LEVEL 10 // (1-50)
void testLevel() { fill_solid(leds, NUM_LEDS, CRGB(TEST_LEVEL, 0, 0)); }
void testCorners() {
  FastLED.clear();
  leds[getPixelNumber(0, 0) * SEGMENTS] = CRGB(1, 0, 0);
  leds[getPixelNumber(WIDTH - 1, HEIGHT - 1) * SEGMENTS] = CRGB(2, 0, 0);
}
void testScaleOne() {
  if (loadingFlag) { loadingFlag = false; scale = 30; }
  fill_solid(leds, NUM_LEDS, CRGB(scale, 0, 0));
}
void testScaleTwo() {
  if (loadingFlag) { loadingFlag = false; scale = 40; }
  fill_solid(leds, NUM_LEDS, CRGB(scale, 0, 0));
}
void testPalette() { currentPalette = OceanColors_p; fill_solid(leds, NUM_LEDS, currentPalette[0]); }
void testText() { fillString("Test", CRGB::Red); }
void testBlocking() {
  for (int i = 1; i <= 5; i++) { fill_solid(leds, NUM_LEDS, CRGB(i, 0, 0)); FastLED.show(); delay(200); }
}
void testOnePastTheEnd() {
  for (int i = 0; i <= NUM_LEDS; i++)
    leds[i] = CRGB::Red;
}
void testOtherArray() {
  static byte rows[3][2];
  for (int i = 0; i < 4; i++)
    rows[i][0] = i;
}
void testAllowed(CRGB *part) { part[NUM_LEDS / 2] = CRGB::Red; }
void testPointers() {
  testAllowed(leds);
  for (CRGB *led = leds; led < &leds[NUM_LEDS]; led++) led->g = 1;
}
void testEndless() { while (true) delay(10); }
int testRecursion(int depth) { return depth < 0 ? 0 : testRecursion(depth + 1) + random(5); }
void testNoEnd() { leds[0].r = testRecursion(random(5)); }
#if __has_include("fl/channels/bus_traits.h")
void testDriver(CRGB *data) { FastLED.addLeds<WS2812, 5, GRB, fl::Bus::SPI>(data, 1); } // only has to compile
#endif
`;

async function build(sketch, extraFiles = []) {
  const out = path.join(outDir, '..', 'test', sketch.name);
  const info = await buildFirmware(sketch, console.log, { out, extraFiles });
  return { sketch, info, module: await WebAssembly.compile(readFileSync(path.join(out, 'firmware.wasm'))) };
}
// The simulator's own features are tested with the original sketch: it has the text, the palettes and the noise.
const ORIGINAL = 'ChristmasLedMatrix';
const builds = [];
for (const sketch of sketches) {
  builds.push(await build(sketch, sketch.name === ORIGINAL ? [{ name: 'test.ino', text: testEffects }] : []));
}
const built = (name) => builds.find((b) => b.sketch.name === name) ?? assert.fail(`${name} is not in sim.config.mjs`);
const { info, module } = built(ORIGINAL);
const indexOf = (fn) => info.effects.findIndex((e) => e.fn === fn);
const lineOf = (code) => testEffects.slice(0, testEffects.indexOf(code)).split('\n').length;

async function run(fn, seed = 1) {
  const fw = await Firmware.create(module, info, seed);
  fw.setParam('BRIGHTNESS', 255);
  if (fn) fw.select(indexOf(fn));
  return fw;
}
/** The red value of the top left LED; the test effects paint the whole matrix with it. */
function red(fw, ms = 500) {
  fw.advance(ms);
  return fw.picture.rgb[0];
}
function crash(fw, ms) {
  try {
    fw.advance(ms);
  } catch (error) {
    return describeCrash(error);
  }
  assert.fail('expected a crash');
}

// ---------- the sketches ----------
for (const { sketch, info, module } of builds) {
  for (const [index, effect] of info.effects.entries()) {
    if (testEffects.includes(`void ${effect.fn}()`)) continue;
    test(`${sketch.name}: ${effect.label} (${effect.fn}) runs for a minute`, async () => {
      const fw = await Firmware.create(module, info, 1);
      fw.setParam('BRIGHTNESS', 255);
      fw.select(index);
      let lit = false;
      try {
        for (let second = 0; second < 60; second++) {
          fw.advance(1000);
          lit ||= fw.picture.rgb.some((value) => value > 0);
        }
      } catch (error) {
        assert.fail(describeCrash(error));
      }
      assert.ok(lit, 'it never turned on a single LED');
      assert.equal(fw.effect, index, 'the chosen effect has to stay');
    });
  }
}

test('autoplay, next and previous go through the modes as on the board', async () => {
  const fw = await run(null);
  const mode = () => info.effects[fw.effect].mode;
  fw.select(info.effects.findIndex((e) => e.mode === 1));
  fw.setParam('scale', 177);
  fw.autoplay(true, 5);
  fw.advance(7000);
  assert.equal(mode(), 2);
  assert.notEqual(fw.params()[info.params.findIndex((p) => p.name === 'scale')], 177, 'belonged to the previous effect');
  fw.autoplay(false, 5);
  fw.advance(20000);
  assert.equal(mode(), 2);
  fw.stepMode(-1);
  fw.advance(3000);
  assert.equal(mode(), 1);
});

test('Frostlight: autoplay lets a scene play to its end', async () => {
  const scenes = built('Frostlight');
  const fw = await Firmware.create(scenes.module, scenes.info, 1);
  const mode = () => scenes.info.effects[fw.effect].mode;
  fw.select(scenes.info.effects.findIndex((e) => e.mode === 0));
  fw.autoplay(true, 1);
  fw.advance(5000);
  assert.equal(mode(), 0, 'one second has passed long ago, but the scene is not over');
  fw.advance(15000);
  assert.equal(mode(), 1, 'the next scene starts once the first one is over');
});

// ---------- the text ----------
test('every Ukrainian letter has a shape of its own', async () => {
  const shapes = new Map();
  for (const letter of 'АБВГҐДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯабвгґдеєжзиіїйклмнопрстуфхцчшщьюя?') {
    const fw = await run('fillString');
    fw.setParam('TEXT_SPEED', 50);
    fw.setText(letter, 0xffffff);
    fw.advance(50 * (fw.width / 2 + 3)); // it has reached the middle of the matrix
    const shape = Buffer.from(fw.picture.rgb).toString('hex');
    assert.ok(!shapes.has(shape), `${letter} looks like ${shapes.get(shape)}`);
    shapes.set(shape, letter);
  }
});

test('the text runs in both directions, one step every TEXT_SPEED ms', async () => {
  for (const direction of [1, 0]) {
    const fw = await run('fillString');
    fw.setParam('TEXT_DIRECTION', direction);
    for (const speed of [30, 120]) {
      fw.setParam('TEXT_SPEED', speed);
      fw.advance(20000);
      assert.ok(Math.abs(1000 / fw.rate - speed) < 2, `${speed} ms chosen, ${1000 / fw.rate} ms measured`);
    }
  }
});

// ---------- the picture ----------
test('the picture is the right way up, whatever the wiring', async () => {
  const fw = await run('testCorners');
  fw.advance(500);
  const { rgb } = fw.picture;
  assert.equal(rgb[(fw.height - 1) * fw.width * 3], 1, 'x = 0, y = 0 is the bottom left corner');
  assert.equal(rgb[(fw.width - 1) * 3], 2, 'the last x and y are the top right corner');
});

test('the same seed gives the same picture', async () => {
  const picture = async (seed) => {
    const fw = await run('snowRoutine', seed);
    fw.advance(3000);
    return Buffer.from(fw.picture.rgb).toString('hex');
  };
  assert.equal(await picture(3), await picture(3));
  assert.notEqual(await picture(3), await picture(4));
});

test('an effect that draws in a loop with delay() is shown step by step', async () => {
  const fw = await run('testBlocking');
  const seen = [];
  for (let ms = 0; ms < 2000; ms += 16) {
    const value = red(fw, 16);
    if (value && value !== seen.at(-1)?.value) seen.push({ value, at: fw.picture.at });
  }
  assert.deepEqual(seen.slice(0, 5).map((s) => s.value), [1, 2, 3, 4, 5]);
  for (let i = 1; i < 5; i++) assert.ok(Math.abs(seen[i].at - seen[i - 1].at - 200) < 20, `${seen[i].at - seen[i - 1].at} ms`);
});

test('one frame at a time', async () => {
  const fw = await run('testBlocking');
  const seen = Array.from({ length: 4 }, () => {
    fw.advanceToNextPicture();
    return fw.picture.rgb[0];
  });
  assert.deepEqual(seen, [1, 2, 3, 4]);
});

// ---------- settings ----------
test('a #define can be changed while the effect runs', async () => {
  const fw = await run('testLevel');
  assert.equal(red(fw), 10);
  fw.setParam('TEST_LEVEL', 25);
  assert.equal(red(fw), 25);
  fw.select(indexOf('testText'));
  fw.select(indexOf('testLevel'));
  assert.equal(red(fw), 25, 'it is declared once for the whole sketch, so it stays');
  fw.setParam('TEST_LEVEL', null);
  assert.equal(red(fw), 10);
});

test('a value that effects set for themselves belongs to one effect', async () => {
  const fw = await run('testScaleOne');
  assert.equal(red(fw), 30);
  fw.setParam('scale', 77);
  assert.equal(red(fw), 77);
  fw.select(indexOf('testScaleTwo'));
  assert.equal(red(fw), 40);
  fw.select(indexOf('testScaleOne'));
  assert.equal(red(fw), 30);
  fw.setParam('scale', 77);
  fw.setParam('scale', null);
  assert.equal(red(fw), 30);
});

test('palettes', async () => {
  const fw = await run('testPalette');
  const first = (name) => [...fw.paletteColors(info.palettes.indexOf(name)).slice(0, 3)];
  fw.advance(500);
  assert.deepEqual([...fw.picture.rgb.slice(0, 3)], first('OceanColors_p'));
  fw.setPalette('PartyColors_p');
  fw.advance(500);
  assert.deepEqual([...fw.picture.rgb.slice(0, 3)], first('PartyColors_p'));
});

test('text', async () => {
  const picture = async (text, color) => {
    const fw = await run('testText');
    fw.setText(text, color);
    fw.advance(3000);
    return fw.picture.rgb;
  };
  const original = await picture(null, null);
  assert.deepEqual(await picture('Test', null), original);
  assert.notDeepEqual(await picture('HHHH', null), original);
  const blue = await picture(null, 0x0000ff);
  assert.ok(blue.some((v, i) => i % 3 === 2 && v) && !blue.some((v, i) => i % 3 !== 2 && v));
  await picture('ї'.repeat(500), null); // must not hang
});

// ---------- mistakes ----------
test('writing outside an array is reported with its place in the sketch', async () => {
  const fw = await run('testOnePastTheEnd');
  const leds = crash(fw, 500);
  assert.ok(leds.startsWith(`test.ino, line ${lineOf('leds[i] =')}: index ${fw.leds} is outside the array, which has ${fw.leds} elements`), leds);
  assert.match(leds, /\nIn testOnePastTheEnd\(\)/);
  const other = crash(await run('testOtherArray'), 500);
  assert.ok(other.startsWith(`test.ino, line ${lineOf('rows[i][0] =')}: index 3 is outside the array, which has 3 elements (0-2)`), other);
});

test('pointers into an array are not mistaken for mistakes', async () => {
  const fw = await run('testPointers');
  fw.advance(500);
  assert.equal(fw.picture.rgb[1], 1);
});

test('an endless loop ends the way it does on the ESP32', async () => {
  assert.match(crash(await run('testEndless'), 10000), /watchdog/);
});

test('endless recursion names the function', async () => {
  assert.match(crash(await run('testNoEnd'), 500), /In testRecursion\(\)/);
});

test('the call chain is read from Chrome and Firefox errors', () => {
  const describe = (stack) => describeCrash(Object.assign(new Error('x'), { stack }));
  const expected = 'WebAssembly: x\nIn drawLetter(), called from loop()';
  assert.equal(describe('Error: x\n    at drawLetter(int) (wasm://wasm/1:wasm-function[3]:0x1)\n    at loop() (wasm://wasm/1:wasm-function[4]:0x2)'), expected);
  assert.equal(describe('drawLetter(int)@http://localhost/firmware.wasm:wasm-function[3]:0x1\nloop()@http://localhost/firmware.wasm:wasm-function[4]:0x2'), expected);
});

// ---------- reading the sketch ----------
test('effects and settings are found in the code', () => {
  const text = [
    '#define COUNT 3 // how many', '#define SIZE 4', '#define LEVEL 10 // (від 0 до 50)', 'int data[SIZE];',
    'boolean loadingFlag;', 'void helper() { data[0] = LEVEL; }', 'void fire() { helper(); }', '// void ghost() {}',
    'void draftRoutine() { int x = COUNT; }',
    'void customModes() { switch (0) { case 0: fire(); break; case 1: fillString("a", 1); break; case 2: fillString("b", 1); break; } }',
    'void loop() { customModes(); }',
  ].join('\r\n');
  const { meta, cpp } = transformSketch({ files: [{ name: 'a.ino', text }], headers: [] }, config);
  assert.deepEqual(meta.effects.map((e) => [e.id, e.label, e.draft, e.params]), [
    ['fire', 'Fire', false, ['LEVEL']],
    ['fillString-1', 'Text: a', false, []],
    ['fillString-2', 'Text: b', false, []],
    ['draftRoutine', 'Draft', true, ['COUNT']],
  ]);
  assert.deepEqual(meta.params.map((p) => [p.name, p.min, p.max]), [['COUNT', 1, 20], ['LEVEL', 0, 50]]);
  assert.match(cpp, /#define SIZE 4/);
  assert.match(cpp, /static int LEVEL = 10;/);
  assert.equal(blank('a // "b"\n"c//"'), 'a       \n"   "');
});
