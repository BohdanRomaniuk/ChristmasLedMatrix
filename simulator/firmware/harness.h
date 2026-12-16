// Included at the end of the sketch's own file, so it can reach the sketch's globals.
// It runs the real setup() and loop(); none of the effect logic is repeated here.
#pragma once
#include <vector>

#include "hooks.h"

#define SIM_EXPORT(name) extern "C" __attribute__((export_name(#name), used))

// Receives each finished frame: RGB bytes with the top row first, and the time at which it is visible.
extern "C" __attribute__((import_module("env"), import_name("frame")))
void hostFrame(const uint8_t *rgb, double ms, int brightness, uint32_t milliamps);

// ---------- the LED strip ----------
static CRGB simStripData[NUM_LEDS];  // what the LEDs received, in strip order
static int simBrightness = 0;        // after FastLED's power limit
static uint32_t simMilliwatts = 0;
static uint32_t simTransferUs = 0;

// Takes the place of the WS2812 output. Color correction is left out on purpose: it compensates for
// the tint of real LEDs, which a screen does not have.
class SimStrip : public CLEDController {
 public:
  static void replaceAll() {
    std::vector<CLEDController *> old;
    for (CLEDController *strip = head(); strip; strip = strip->next()) old.push_back(strip);
    for (CLEDController *strip : old) remove(strip, 0);
    for (CLEDController *strip : old) {
      (new SimStrip())  // adds itself to FastLED's list
          ->setLeds(strip->leds(), strip->size()).setTemperature(strip->getTemperature());
    }
  }
  void init() override {}
  void show(const CRGB *data, int count, uint8_t brightness) override {
    receive(data, 1, abs(count), brightness);
    simMilliwatts += calculate_unscaled_power_mW(data, abs(count)) * brightness / 256;
  }
  void showColor(const CRGB &color, int count, uint8_t brightness) override {
    receive(&color, 0, count, brightness);
    simMilliwatts += calculate_unscaled_power_mW(&color, 1) * count * brightness / 256;
  }

 private:
  // The second one is for FastLED 3.10.3, which has no function to remove a strip from its list.
  template <class C> static auto remove(C *strip, int) -> decltype(strip->removeFromDrawList()) { strip->removeFromDrawList(); }
  template <class C> static void remove(C *, long) { C::m_pHead = C::m_pTail = nullptr; }

  void receive(const CRGB *from, int step, int count, uint8_t brightness) {
    const ptrdiff_t first = leds() - ::leds;
    if (first < 0 || first + count > NUM_LEDS) return;
    const CRGB scale = getAdjustment(brightness);
    for (int i = 0; i < count; i++, from += step) {
      simStripData[first + i] = CRGB(scale8(from->r, scale.r), scale8(from->g, scale.g), scale8(from->b, scale.b));
    }
    simBrightness = brightness;
    // WS2812 takes 1.25 us per bit and then a pause. Several strips are sent at the same time.
    simTransferUs = max(simTransferUs, (uint32_t)count * 30 + 300);
  }
};

struct SimFrames : fl::EngineEvents::Listener {
  void onEndFrame() override {
    static uint8_t rgb[WIDTH * HEIGHT * 3];
    uint8_t *out = rgb;
    for (int row = HEIGHT - 1; row >= 0; row--) {
      for (int col = 0; col < WIDTH; col++) {
        const CRGB &c = simStripData[getPixelNumber(col, row) * SEGMENTS];
        *out++ = c.r;
        *out++ = c.g;
        *out++ = c.b;
      }
    }
    simSpend(simTransferUs);
    hostFrame(rgb, simMicros / 1000.0, simBrightness, simMilliwatts / 5);
    simMilliwatts = simTransferUs = 0;
  }
};

// ---------- choices made on the page ----------
static bool simHold = true;     // stay on the chosen effect
static bool simFading = false;  // a change asked for with next/previous is in progress
static char simTextBuffer[256];
static bool simTextOn = false;
static int32_t simTextColorValue = -1;
static int simPaletteId = -1;

String simText(const char *original) { return String(simTextOn ? simTextBuffer : original); }
uint32_t simTextColor(uint32_t original) { return simTextColorValue < 0 ? original : (uint32_t)simTextColorValue; }
CRGBPalette16 simPalette(const CRGBPalette16 &original) { return simPaletteId < 0 ? original : simPaletteAt(simPaletteId); }

static const int SIM_PARAMS = sizeof simIsPerEffect / sizeof *simIsPerEffect;
static struct { int original, chosen; bool isChosen; } simParams[SIM_PARAMS];

int simAssign(int id, int original) {
  simParams[id].original = original;
  return simParams[id].isChosen ? simParams[id].chosen : original;
}
static void simResetParam(int id) {
  if (!simParams[id].isChosen) return;
  simParams[id].isChosen = false;
  simParamSet(id, simParams[id].original);
}
static void simResetEffectParams() {
  for (int id = 0; id < SIM_PARAMS; id++) {
    if (simIsPerEffect[id]) simResetParam(id);
  }
}

// After the firmware moved to another mode by itself.
static void simCheckMode(int8_t before) {
  if (thisMode == before) return;
  simDraft = -1;
  simResetEffectParams();
}

static void simEndFade() {
#if (SMOOTH_CHANGE == 1)
  fadeMode = 4;
#endif
  simFading = false;
  fadeBrightness = BRIGHTNESS;
  FastLED.setBrightness(BRIGHTNESS);
}

// ---------- called from JavaScript ----------
SIM_EXPORT(sim_init) void simInit(uint32_t seed) {
  randomSeed(seed);
  setup();
  SimStrip::replaceAll();
  static SimFrames frames;
  fl::EngineEvents::addListener(&frames);
  for (int id = 0; id < SIM_PARAMS; id++) simParams[id].original = simParamGet(id);
  AUTOPLAY = false;
}

SIM_EXPORT(sim_run) void simRun(double untilMs) {
  const uint64_t until = (uint64_t)(untilMs * 1000);
  while (simMicros < until) {
    const int8_t modeBefore = thisMode;
    simLoopStart = simMicros;
    simInLoop = true;
    loop();
    simInLoop = false;

    // The text effect moves on by itself at the end of the line, even with AUTOPLAY off.
#if (SMOOTH_CHANGE == 1)
    if (simHold && !simFading && fadeMode != 4) simEndFade();
    if (fadeMode == 4) simFading = false;
#else
    if (simHold && !simFading) thisMode = modeBefore;
    simFading = false;
#endif
    simCheckMode(modeBefore);
    simMicros += 1000;
  }
}

SIM_EXPORT(sim_now) double simNow() { return simMicros / 1000.0; }

// draft is the number of an effect that is not in the mode list, or -1.
SIM_EXPORT(sim_select) void simSelect(int mode, int draft) {
  if (draft < 0) thisMode = mode;
  simDraft = draft;
  simResetEffectParams();
  modeCode = 255;  // the effect sets its own
  fullTextFlag = false;
  loadingFlag = true;
  autoplayTimer = millis();
  simEndFade();
  FastLED.clear();
}

SIM_EXPORT(sim_step_mode) void simStepMode(int direction) {
  const int8_t modeBefore = thisMode;
  simFading = true;
  autoplayTimer = millis();
  if (direction > 0) nextMode(); else prevMode();
  simCheckMode(modeBefore);
}

SIM_EXPORT(sim_autoplay) void simAutoplay(int on, int seconds) {
  simHold = !on;
  AUTOPLAY = on;
  autoplayTime = (uint32_t)seconds * 1000;
  autoplayTimer = millis();
}

SIM_EXPORT(sim_autoplay_seconds) int simAutoplaySeconds() { return AUTOPLAY_PERIOD; }
SIM_EXPORT(sim_mode) int simMode() { return thisMode; }
SIM_EXPORT(sim_draft) int simDraftNow() { return simDraft; }
SIM_EXPORT(sim_width) int simWidth() { return WIDTH; }
SIM_EXPORT(sim_height) int simHeight() { return HEIGHT; }
SIM_EXPORT(sim_leds) int simLeds() { return NUM_LEDS; }
SIM_EXPORT(sim_param_get) int simGet(int id) { return simParamGet(id); }
SIM_EXPORT(sim_param_set) void simSet(int id, int value) {
  simParams[id].chosen = value;
  simParams[id].isChosen = true;
  simParamSet(id, value);
}
SIM_EXPORT(sim_param_reset) void simReset(int id) { simResetParam(id); }

SIM_EXPORT(sim_palette) void simUsePalette(int id) {
  simPaletteId = id;
  loadingFlag = true;
}
SIM_EXPORT(sim_palette_colors) const uint8_t *simPaletteColors(int id) {
  static CRGBPalette16 palette;
  palette = simPaletteAt(id);
  return palette.entries[0].raw;
}

SIM_EXPORT(sim_text_buffer) char *simTextPointer() { return simTextBuffer; }
SIM_EXPORT(sim_text) void simUseText(int on, int color) {
  simTextOn = on;
  simTextColorValue = color;
}
