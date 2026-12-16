// Calls that tools/sketch.mjs inserts into its copy of the sketch. Defined in harness.h.
#pragma once
#include <type_traits>

#include "runtime.h"

bool simRunDraft();                                       // runs an effect that is not in the mode list
CRGBPalette16 simPalette(const CRGBPalette16 &original);  // the palette chosen on the page, if any
String simText(const char *original);                     // the text typed on the page, if any
uint32_t simTextColor(uint32_t original);
int simAssign(int param, int original);                   // a value an effect sets for itself, or the slider's

// Checks the index of an array of colors. The compiler checks all other arrays (-fsanitize=array-bounds),
// but for classes such as CRGB it accepts an index one past the end, the most common mistake of all.
template <class Array>
int simIndex(const Array &, int index, const char *file = __builtin_FILE(), int line = __builtin_LINE()) {
  const int length = std::extent<Array>::value;  // 0 for a pointer, whose length is not known
  if (length && (index < 0 || index >= length)) simCrashOutside(file, line, index, length);
  return index;
}

// Which part of the ESP32 sends the data (`addLeds<..., fl::Bus::SPI>`, only in newer versions of FastLED)
// makes no difference here, so every choice compiles.
#if __has_include("fl/channels/bus_traits.h")
namespace fl {
template <Bus B, u8 Which> struct BusTraits : BusTraits<Bus::BIT_BANG> {};
}
#endif
