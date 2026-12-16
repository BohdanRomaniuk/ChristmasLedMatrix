// Finds or downloads what is needed to compile the sketch: Zig (a self-contained Clang) and FastLED.
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { existsSync, mkdirSync, readFileSync, renameSync, rmSync, writeFileSync } from 'node:fs';
import { homedir } from 'node:os';
import path from 'node:path';

// Archive name, type and SHA-256 as published on https://ziglang.org/download/index.json
const ZIG_VERSION = '0.17.1';
const ZIG_BUILDS = {
  'win32-x64': ['x86_64-windows', 'zip', 'b03f477a1943673e02aca0f570e8030dffd536ce1f45cbc4d3326ec31159562e'],
  'win32-arm64': ['aarch64-windows', 'zip', '4789895bdb1e312a2ea73b2a7c0a0cc8d2ab62ba6976e834a7c54cf443377c15'],
  'linux-x64': ['x86_64-linux', 'tar.xz', '3581863e3cbcfd0fce0efc682ce7e9e93da96668a977791d356a26d2a7e9b17a'],
  'linux-arm64': ['aarch64-linux', 'tar.xz', 'a1546d5646eb184437918d6635ca6b762a0e889eac09cef720ee7a1ed3fe7795'],
  'darwin-arm64': ['aarch64-macos', 'tar.xz', '75f1bc7a1e9852f17ec9a0c1895f767c4ec56d46bc8a834920eece1d0359dd8d'],
  'darwin-x64': ['x86_64-macos', 'tar.xz', '9af07b20319fbd0c92ee46ad23e81d6a782b1aaea2cfb8dcbff35f1d2c7ddbb7'],
};

const FASTLED_VERSION = '3.10.10';

/** use(folder) gets an empty temporary folder. Each process has its own: `npm run dev` and `npm test` can run together. */
export async function withTemporaryFolder(near, use) {
  const folder = `${near}.${process.pid}.tmp`;
  rmSync(folder, { recursive: true, force: true });
  mkdirSync(folder, { recursive: true });
  try {
    return await use(folder);
  } finally {
    rmSync(folder, { recursive: true, force: true, maxRetries: 5 }); // a virus scanner may still be reading the files
  }
}

/**
 * Creates `dir` with the help of fill(temporaryFolder), which returns the folder inside it that becomes `dir`.
 * An interrupted run leaves nothing that looks finished.
 */
export const createFolder = (dir, fill) => withTemporaryFolder(dir, async (staging) => {
  const result = await fill(staging);
  if (!existsSync(dir)) renameSync(result, dir);
});

/** Returns the path of the zig binary. ZIG=<path> uses an installed one. */
export async function ensureZig(cacheDir, log) {
  if (process.env.ZIG) return process.env.ZIG;
  const build = ZIG_BUILDS[`${process.platform}-${process.arch}`];
  if (!build) throw new Error(`No Zig download for ${process.platform}-${process.arch}. Install Zig and set ZIG to its path.`);
  const [target, ext, sha256] = build;
  const name = `zig-${target}-${ZIG_VERSION}`;
  const dir = path.join(cacheDir, name);
  const zig = path.join(dir, process.platform === 'win32' ? 'zig.exe' : 'zig');
  if (existsSync(zig)) return zig;

  const url = `https://ziglang.org/download/${ZIG_VERSION}/${name}.${ext}`;
  log(`Downloading the compiler, 50-100 MB, first start only: ${url}`);
  const response = await fetch(url);
  if (!response.ok) throw new Error(`Could not download the compiler: HTTP ${response.status} from ${url}`);
  const data = Buffer.from(await response.arrayBuffer());
  const actual = createHash('sha256').update(data).digest('hex');
  if (actual !== sha256) throw new Error(`Wrong checksum for ${url}\nexpected ${sha256}\nreceived ${actual}`);

  log('Unpacking the compiler...');
  await createFolder(dir, (staging) => {
    const archive = path.join(staging, `archive.${ext}`);
    writeFileSync(archive, data);
    // The tar that comes with Windows reads zip files; a GNU tar earlier in PATH does not.
    const tar = process.platform === 'win32' ? path.join(process.env.SystemRoot ?? 'C:\\Windows', 'System32', 'tar.exe') : 'tar';
    execFileSync(tar, ['-xf', archive, '-C', staging]);
    return path.join(staging, name);
  });
  return zig;
}

/** Prefers the copy the Arduino IDE builds with, so the simulator matches the board. */
export async function ensureFastLED(cacheDir, log) {
  const hasFastLED = (dir) => existsSync(path.join(dir, 'src', 'FastLED.h'));
  const { FASTLED_DIR, OneDrive } = process.env;
  if (FASTLED_DIR && !hasFastLED(FASTLED_DIR)) throw new Error(`FASTLED_DIR is set, but there is no src/FastLED.h in ${FASTLED_DIR}`);

  const library = ['Arduino', 'libraries', 'FastLED'];
  const downloaded = path.join(cacheDir, `FastLED-${FASTLED_VERSION}`);
  let dir = [
    FASTLED_DIR,
    path.join(homedir(), 'Documents', ...library),
    OneDrive && path.join(OneDrive, 'Documents', ...library),
    path.join(homedir(), ...library),
    downloaded,
  ].find((d) => d && hasFastLED(d));

  if (!dir) {
    log(`FastLED is not in the Arduino libraries folder, downloading ${FASTLED_VERSION}...`);
    await createFolder(downloaded, (staging) => {
      const clone = path.join(staging, 'FastLED');
      execFileSync('git', ['-c', 'advice.detachedHead=false', 'clone', '--quiet', '--depth', '1', '--branch', FASTLED_VERSION,
        'https://github.com/FastLED/FastLED.git', clone], { stdio: 'inherit' });
      return clone;
    });
    dir = downloaded;
  }
  const version = /^version=(.+)$/m.exec(readFileSync(path.join(dir, 'library.properties'), 'utf8'))?.[1].trim() ?? 'unknown';
  return { dir, version };
}
