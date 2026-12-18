// What the simulator needs to know about the sketches that it cannot work out by itself.
export default {
  // Each sketch is a folder with a .ino file of the same name, and gets a tab. The first one opens first.
  sketches: [
    {
      dir: '../src/Frostlight',
      // Kept as in the sketch, next to fixedDefines below: the figures are drawn exactly this wide (all *_W but
      // the wall), and every scene for 21 columns on the left.
      fixedDefines: ['SECTION', /^(?!WALL_W$)\w+_W$/],
      // Names in the list of effects. Without one, the name comes from the function: fireRoutine is "Fire".
      labels: {
        dragonsleighScene: 'The dragon pulls the sleigh',
        giftpileScene: 'Too many presents',
        truckScene: 'The Christmas truck',
        deadbulbScene: 'One dead bulb',
        cattreeScene: 'The cat and the tree',
        fireplaceScene: 'Boots in the fireplace',
        cookiesScene: 'Cookies for Santa',
        cartreeScene: 'Bringing the tree home',
        gingerbreadScene: 'The gingerbread men run away',
        adventScene: 'The Advent calendar',
        sweaterScene: 'The Christmas sweater',
        kingsScene: 'Three kings follow the star',
        candlesScene: 'An angel lights the candles',
        baublesScene: 'Baubles that knock',
        snowglobesScene: 'Two snow globes',
        fireworksScene: 'Christmas fireworks',
        yeargiftsScene: 'Four presents, one year',
        villageScene: 'Christmas Eve in the village',
        bellsScene: 'Bells ring Shchedryk',
        snowmanScene: 'The snowmen build themselves',
        santaScene: 'Santa and the tree',
        peekScene: "Who's at the window?",
        snowballScene: 'Snowball fight',
        grinchScene: 'The Grinch',
      },
    },
    { dir: '../src/ChristmasLedMatrix' },
  ],

  // The rest applies to every sketch. A name that a sketch does not have is skipped.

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
    WALL_W: { label: 'Columns hidden by the wall', min: 0, max: 12 },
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
