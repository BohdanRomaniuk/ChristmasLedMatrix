// What the simulator needs to know about the sketch that it cannot work out by itself.
export default {
  sketchDir: '../src/ChristmasLedMatrix',

  // Function whose `switch` maps mode numbers to effects, and the #define with their count.
  dispatcher: 'customModes',
  modesAmount: 'MODES_AMOUNT',

  // Numeric #defines that must stay compile-time constants (wiring, font size, ...).
  // Anything used in #if, array sizes or template arguments is left alone automatically.
  fixedDefines: [/_SCALE$/, 'MATRIX_TYPE', 'LET_WIDTH', 'LET_HEIGHT', 'MODES_AMOUNT', 'STATUS_PERIOD'],

  // Shown for every effect instead of only those that use them.
  globalParams: ['BRIGHTNESS', 'EFFECT_SPEED', 'CURRENT_LIMIT'],

  // Plain global variables that are worth a slider.
  variables: {
    speed: { label: 'Noise speed', min: 0, max: 120 },
    scale: { label: 'Noise scale', min: 1, max: 200 },
  },

  // Slider overrides. Without one, the range comes from the comment next to the #define
  // ("від 0 до 230", "(0-255)") or is guessed from the value.
  // A function receives all numeric #defines of the sketch.
  params: {
    BRIGHTNESS: { label: 'Brightness' },
    EFFECT_SPEED: { label: 'Effect interval, ms', min: 10, max: 300 },
    CURRENT_LIMIT: { label: 'Current limit, mA', min: 500, max: 60000, step: 500 },
    TEXT_SPEED: { label: 'Text interval, ms', min: 10, max: 300 },
    TEXT_HEIGHT: { min: 0, max: (d) => Math.max(0, d.HEIGHT - d.LET_HEIGHT) },
    SPACE: { min: 0, max: 5 },
    BALL_SIZE: { min: 1, max: (d) => Math.min(d.WIDTH, d.HEIGHT) },
    TRACK_STEP: { max: 255 },
    TAIL_STEP: { max: 255 },
    BRIGHT_STEP: { max: 255 },
  },

  // FastLED palettes offered next to the ones defined in the sketch.
  builtinPalettes: [
    'RainbowColors_p', 'RainbowStripeColors_p', 'PartyColors_p', 'OceanColors_p',
    'LavaColors_p', 'ForestColors_p', 'CloudColors_p', 'HeatColors_p',
  ],
};
