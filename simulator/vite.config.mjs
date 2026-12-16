import { readFileSync } from 'node:fs';
import path from 'node:path';
import { defineConfig } from 'vite';
import { buildFirmware, outDir, sketchDir } from './tools/build-firmware.mjs';

const FILES = { 'firmware.json': 'application/json', 'firmware.wasm': 'application/wasm' };

/** Puts the compiled sketch at generated/, and on the dev server compiles it again after every save. */
function firmware() {
  return {
    name: 'firmware',

    // `vite build`
    async generateBundle() {
      await buildFirmware();
      for (const name of Object.keys(FILES)) {
        this.emitFile({ type: 'asset', fileName: `generated/${name}`, source: readFileSync(path.join(outDir, name)) });
      }
    },

    // `vite`
    async configureServer(server) {
      let error = null;
      let running = false;
      let changed = false;
      const build = async () => {
        changed = true;
        if (running) return;
        running = true;
        while (changed) {
          changed = false;
          try {
            await buildFirmware((message) => server.config.logger.info(message, { timestamp: true }));
            error = null;
            server.ws.send('firmware:built', {});
          } catch (e) {
            error = e.message;
            server.config.logger.error(error, { timestamp: true });
            server.ws.send('firmware:error', { message: error });
          }
        }
        running = false;
      };

      server.middlewares.use('/generated', (request, response, next) => {
        const name = request.url.split('?')[0].slice(1);
        if (!FILES[name]) return next();
        try {
          const content = readFileSync(path.join(outDir, name));
          response.setHeader('Content-Type', FILES[name]);
          response.setHeader('Cache-Control', 'no-store');
          response.end(content);
        } catch {
          response.statusCode = 404; // nothing has been compiled yet
          response.end();
        }
      });
      // Asked by a page that was opened after a build had failed.
      server.ws.on('firmware:status', (_, client) => {
        if (error) client.send('firmware:error', { message: error });
      });

      let timer;
      server.watcher.add(sketchDir);
      server.watcher.on('all', (_, file) => {
        if (path.dirname(path.resolve(file)) !== sketchDir || !/\.(ino|h)$/.test(file)) return;
        clearTimeout(timer);
        timer = setTimeout(build, 100); // editors often write a file in several steps
      });
      await build();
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
