// Used instead of FastLED's own file, which reads the computer's clock. Time is simulated here, see runtime.cpp.
#pragma once
#include <Arduino.h>

#include "platforms/time_platform.h"

namespace fl { namespace platforms {
fl::u32 millis() FL_NO_EXCEPT { return ::millis(); }
fl::u32 micros() FL_NO_EXCEPT { return ::micros(); }
void delay(fl::u32 ms) FL_NO_EXCEPT { ::delay(ms); }
void delayMicroseconds(fl::u32 us) FL_NO_EXCEPT { ::delayMicroseconds(us); }
}}  // namespace fl::platforms
