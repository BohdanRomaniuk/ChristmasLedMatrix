# LED matrix simulator

Runs the real sketch from `../src/ChristmasLedMatrix` in the browser, without an ESP32 or LEDs.
The `.ino` files and FastLED are compiled to WebAssembly, so no effect has to be written twice.

## Start

Needs Node.js 22.18 or newer.

```
cd simulator
npm install
npm run dev
```

Then open http://localhost:5173. The first start takes a few minutes: it downloads a compiler (Zig) and compiles
FastLED. Both go to `.cache/`, about 500 MB, which can be deleted at any time.

| Command | What it does |
|---|---|
| `npm run dev` | The simulator. Compiles the sketch again whenever one of its files is saved, which takes about 4 seconds |
| `npm run firmware` | Only compiles the sketch, to look for errors without a browser |
| `npm test` | Runs every effect for a simulated minute, then checks the simulator's own features |
| `npm run build` | Makes a static site in `dist/` that any web server can host |

Keys: Left and Right for the previous and next mode, Space to pause, full stop for a single frame.

## Trying out a new effect

1. Write `void myEffect() { ... }` in any `.ino` file of the sketch and save.
2. It appears under "Not in the mode list yet". `customModes()` does not have to mention it.
3. Adjust it with the sliders. "Changed values" lists the lines to put in the sketch.
4. Add it to the `switch` in `customModes()` and increase `MODES_AMOUNT`.

The sliders come from the numeric `#define`s that the effect uses. The comment next to a `#define` becomes the hint,
and `від 0 до 230` or `(0-255)` in it sets the range. Exceptions are in `sim.config.mjs`.

For another matrix, change `WIDTH`, `HEIGHT`, `MATRIX_TYPE` and the other settings at the top of the sketch and save.

## Differences from the board

- Sending a frame takes as long as on WS2812 (30 µs per LED), but calculations take no time.
  An effect that is too slow for the ESP32 still runs smoothly here.
- These stop the simulator with a message that names the file and line: an index outside an array, division by zero,
  a missing `return`. The ESP32 would damage other data or restart.
- `loop()` may run for 5 seconds, like with the watchdog on the ESP32.
- Code inside `#if defined(ESP32)` is left out. WiFi, sensors and other hardware belong there.
- `setCorrection()` has no effect: it compensates for the tint of real LEDs.
- The current is FastLED's estimate for the LEDs.

## How it works

| File | Role |
|---|---|
| `sim.config.mjs` | What cannot be read from the sketch: slider names and ranges, constants to leave alone |
| `tools/sketch.mjs` | Joins the `.ino` files like the Arduino IDE does and finds effects, constants and palettes |
| `tools/toolchain.mjs` | Finds FastLED, downloads the compiler |
| `tools/build-firmware.mjs` | Compiles everything to `.cache/out/firmware.wasm` |
| `firmware/Arduino.h`, `runtime.cpp` | The Arduino functions the sketch uses, with a simulated clock |
| `firmware/harness.h` | Calls `setup()` and `loop()` and takes the place of the LED strip |
| `firmware/fastled/` | Replacements for three FastLED files that expect a desktop computer |
| `src/firmware.ts`, `worker.ts`, `player.ts` | Run the firmware in a Web Worker, apart from the page |
| `src/main.ts`, `controls.ts`, `thumbnails.ts`, `renderer.ts` | The page: settings, list of effects, drawing |

The simulator works on a copy and never changes the sketch. It needs these names in it:

- `leds`, `thisMode`, `modeCode`, `loadingFlag`, `fadeMode`, `fadeBrightness`, `fullTextFlag`, `autoplayTime`, `autoplayTimer`
- `customModes()`, `nextMode()`, `prevMode()`, `getPixelNumber()`
- `WIDTH`, `HEIGHT`, `SEGMENTS`, `NUM_LEDS`, `BRIGHTNESS`, `CURRENT_LIMIT`, `SMOOTH_CHANGE`, `AUTOPLAY`, `AUTOPLAY_PERIOD`

FastLED comes from the Arduino libraries folder, so it is the version the IDE builds with. 3.10.3 and 3.10.10 are tested.
If it is not there, 3.10.10 is downloaded with git. To use other copies, set `FASTLED_DIR` to the folder of FastLED
or `ZIG` to the Zig program.
