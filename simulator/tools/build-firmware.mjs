// Compiles the sketch together with FastLED to .cache/out/firmware.wasm and describes it in firmware.json.
import { execFile } from 'node:child_process';
import { createHash } from 'node:crypto';
import { existsSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from 'node:fs';
import { availableParallelism } from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { promisify } from 'node:util';
import config from '../sim.config.mjs';
import { readSketch, transformSketch } from './sketch.mjs';
import { createFolder, ensureFastLED, ensureZig, withTemporaryFolder } from './toolchain.mjs';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const cacheDir = path.join(root, '.cache');
const firmwareDir = path.join(root, 'firmware');
export const outDir = path.join(cacheDir, 'out');
export const sketchDir = path.resolve(root, config.sketchDir);

// FASTLED_STUB_IMPL selects FastLED's "no hardware" platform. With __wasm__ defined it would expect Emscripten.
const COMMON_FLAGS = [
  '-target', 'wasm32-wasi', '-std=gnu++17', '-fno-exceptions', '-fno-rtti', '-w', '-fno-sanitize=undefined',
  '-DARDUINO=10819', '-DFASTLED_STUB_IMPL', '-DFASTLED_NO_ARDUINO_STUBS', '-DFASTLED_MULTITHREADED=0', '-U__wasm__',
];
const LIBRARY_FLAGS = [...COMMON_FLAGS, '-O2', '-ffunction-sections', '-fdata-sections'];
// Mistakes in an effect end with a message (see runtime.cpp) instead of silently damaging memory.
const SKETCH_CHECKS = 'array-bounds,return,integer-divide-by-zero';
// -finline-hint-functions: the sketch's functions are not merged, so error messages can name them.
const SKETCH_FLAGS = [...COMMON_FLAGS, '-O1', '-finline-hint-functions', `-fsanitize=${SKETCH_CHECKS}`, `-fno-sanitize-recover=${SKETCH_CHECKS}`];

const includePaths = (fastled) => [firmwareDir, path.join(firmwareDir, 'fastled'), path.join(fastled.dir, 'src')].flatMap((dir) => ['-I', dir]);

/** The compiler rejected the code; the message is its output. */
export class CompileError extends Error {}

/** Zig keeps a copy of all that it compiles in its local cache, so that goes to the temporary folder `work`. */
async function compile(zig, work, args) {
  const env = { ...process.env, ZIG_GLOBAL_CACHE_DIR: path.join(cacheDir, 'zig'), ZIG_LOCAL_CACHE_DIR: path.join(work, 'zig') };
  try {
    await promisify(execFile)(zig, ['c++', ...args], { env, cwd: cacheDir, maxBuffer: 1 << 26 });
  } catch (error) {
    throw new CompileError((error.stderr || error.message).trim());
  }
}

/** FastLED and the Arduino layer do not change between edits of the sketch, so they are compiled once. */
async function compileLibrary(zig, fastled, log) {
  const src = path.join(fastled.dir, 'src');
  // 3.10.3 has its sources in the first two folders, 3.10.10 in the last one. The rest is for particular boards.
  const sources = ['', 'fl', 'fl/build'].map((folder) => path.join(src, folder)).filter(existsSync).flatMap((folder) =>
    readdirSync(folder).filter((f) => f.endsWith('.cpp') && f !== 'stub_main.cpp').map((f) => path.join(folder, f)));
  sources.push(path.join(firmwareDir, 'runtime.cpp'));

  const key = createHash('sha256').update(JSON.stringify([zig, fastled, LIBRARY_FLAGS, sources]));
  for (const file of readdirSync(firmwareDir, { recursive: true, withFileTypes: true })) {
    if (file.isFile() && !/^(harness|hooks)\.h$/.test(file.name)) key.update(readFileSync(path.join(file.parentPath, file.name)));
  }
  const dir = path.join(cacheDir, `fastled-${key.digest('hex').slice(0, 12)}`);

  if (!existsSync(dir)) {
    log(`Compiling FastLED ${fastled.version}, about a minute, first start only...`);
    await createFolder(dir, async (staging) => {
      const objects = path.join(staging, 'objects');
      mkdirSync(objects);
      const queue = [...sources];
      const worker = async () => {
        for (let file; (file = queue.pop()); ) {
          const object = path.join(objects, `${path.relative(src, file).replace(/\W+/g, '_')}.o`);
          await compile(zig, staging, [...LIBRARY_FLAGS, ...includePaths(fastled), '-c', file, '-o', object]);
        }
      };
      await Promise.all(Array.from({ length: Math.min(8, availableParallelism()) }, worker));
      return objects;
    });
  }
  return readdirSync(dir).map((f) => path.join(dir, f));
}

/** Drops debug info, 98% of the file. Function names stay: error messages use them. */
function stripDebugInfo(wasm) {
  const kept = [wasm.subarray(0, 8)];
  for (let at = 8; at < wasm.length; ) {
    const start = at;
    const readNumber = () => { // LEB128
      let value = 0;
      for (let shift = 0; ; shift += 7) {
        const byte = wasm[at++];
        value |= (byte & 127) << shift;
        if (byte < 128) return value >>> 0;
      }
    };
    const isCustom = wasm[at++] === 0;
    const size = readNumber();
    const end = at + size;
    const nameLength = isCustom ? readNumber() : 0;
    if (!wasm.toString('latin1', at, at + nameLength).startsWith('.debug_')) kept.push(wasm.subarray(start, end));
    at = end;
  }
  return Buffer.concat(kept);
}

/** `extraFiles` ([{ name, text }]) are compiled as if they were in the sketch folder. */
export async function buildFirmware(log = console.log, { out = outDir, extraFiles = [] } = {}) {
  mkdirSync(out, { recursive: true });
  const zig = await ensureZig(cacheDir, log);
  const fastled = await ensureFastLED(cacheDir, log);
  const library = await compileLibrary(zig, fastled, log);

  const started = performance.now();
  const { files, headers } = readSketch(sketchDir);
  const { cpp, meta } = transformSketch({ files: [...files, ...extraFiles], headers }, config);
  const wasm = await withTemporaryFolder(out, async (work) => {
    const [source, object, linked] = ['sketch.cpp', 'sketch.o', 'linked.wasm'].map((name) => path.join(work, name));
    writeFileSync(source, cpp);
    await compile(zig, work, [...SKETCH_FLAGS, '-iquote', sketchDir, ...includePaths(fastled), '-c', source, '-o', object]);
    await compile(zig, work, [...COMMON_FLAGS, '-O2', '-mexec-model=reactor', '-Wl,--gc-sections', object, ...library, '-o', linked]);
    return stripDebugInfo(readFileSync(linked));
  });
  const info = { ...meta, fastled: fastled.version, build: createHash('sha256').update(wasm).digest('hex').slice(0, 12) };
  writeFileSync(path.join(out, 'firmware.wasm'), wasm);
  writeFileSync(path.join(out, 'firmware.json'), JSON.stringify(info, null, 1));
  const seconds = ((performance.now() - started) / 1000).toFixed(1);
  log(`Firmware built in ${seconds} s: ${info.effects.length} effects, ${Math.round(wasm.length / 1024)} KB`);
  return info;
}

if (import.meta.main) {
  try {
    await buildFirmware();
  } catch (error) {
    console.error(error instanceof CompileError ? error.message : error);
    process.exitCode = 1;
  }
}
