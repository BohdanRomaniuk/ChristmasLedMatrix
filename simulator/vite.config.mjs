import { readFileSync } from 'node:fs';
import path from 'node:path';
import { defineConfig } from 'vite';
import { buildFirmware, sketches } from './tools/build-firmware.mjs';

const FILES = { 'firmware.json': 'application/json', 'firmware.wasm': 'application/wasm' };
/** The page makes a tab for each of these, in this order. */
const SKETCH_NAMES = JSON.stringify(sketches.map((s) => s.name));

/** Puts each compiled sketch at generated/<sketch>/, and on the dev server compiles a sketch again after every save. */
function firmware() {
  return {
    name: 'firmware',

    // `vite build`
    async generateBundle() {
      for (const sketch of sketches) {
        await buildFirmware(sketch);
        for (const name of Object.keys(FILES)) {
          this.emitFile({ type: 'asset', fileName: `generated/${sketch.name}/${name}`, source: readFileSync(path.join(sketch.out, name)) });
        }
      }
      this.emitFile({ type: 'asset', fileName: 'generated/sketches.json', source: SKETCH_NAMES });
    },

    // `vite`
    async configureServer(server) {
      const errors = new Map(); // sketch name -> what the compiler said
      const waiting = new Set();
      let queue = Promise.resolve();
      // One build at a time: the first one compiles FastLED, which all of them share.
      const build = (sketch) => {
        if (waiting.has(sketch)) return queue;
        waiting.add(sketch);
        queue = queue.then(async () => {
          waiting.delete(sketch); // a save from now on needs another build
          try {
            await buildFirmware(sketch, (message) => server.config.logger.info(message, { timestamp: true }));
            errors.delete(sketch.name);
            server.ws.send('firmware:built', { sketch: sketch.name });
          } catch (e) {
            errors.set(sketch.name, e.message);
            server.config.logger.error(`${sketch.name}: ${e.message}`, { timestamp: true });
            server.ws.send('firmware:error', { sketch: sketch.name, message: e.message });
          }
        });
        return queue;
      };

      server.middlewares.use('/generated', (request, response, next) => {
        const url = decodeURIComponent(request.url.split('?')[0]);
        response.setHeader('Cache-Control', 'no-store');
        if (url === '/sketches.json') {
          response.setHeader('Content-Type', 'application/json');
          return response.end(SKETCH_NAMES);
        }
        const [, name, file] = /^\/([^/]+)\/([^/]+)$/.exec(url) ?? [];
        const sketch = sketches.find((s) => s.name === name);
        if (!sketch || !FILES[file]) return next();
        try {
          const content = readFileSync(path.join(sketch.out, file));
          response.setHeader('Content-Type', FILES[file]);
          response.end(content);
        } catch {
          response.statusCode = 404; // nothing has been compiled yet
          response.end();
        }
      });
      // Asked by a page when it opens: the builds that failed before.
      server.ws.on('firmware:status', (_, client) => {
        for (const [sketch, message] of errors) client.send('firmware:error', { sketch, message });
      });

      const timers = new Map();
      for (const sketch of sketches) server.watcher.add(sketch.dir);
      server.watcher.on('all', (_, file) => {
        const sketch = sketches.find((s) => s.dir === path.dirname(path.resolve(file)));
        if (!sketch || !/\.(ino|h)$/.test(file)) return;
        clearTimeout(timers.get(sketch));
        timers.set(sketch, setTimeout(() => build(sketch), 100)); // editors often write a file in several steps
      });
      // The page opens on the first sketch; the others are compiled after it.
      const first = build(sketches[0]);
      for (const sketch of sketches.slice(1)) build(sketch);
      await first;
    },
  };
}

export default defineConfig({
  base: './',
  plugins: [firmware()],
  build: { target: 'es2022' },
  worker: { format: 'es' },
  server: { watch: { ignored: ['**/.cache/**', '**/dist/**'] } },
});
