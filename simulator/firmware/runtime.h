// Virtual clock and error reporting shared by runtime.cpp and harness.h.
#pragma once
#include <stdint.h>

extern uint64_t simMicros;  // time since power-on
extern bool simInLoop;      // the watchdog only watches loop()
extern uint64_t simLoopStart;

/** Moves the clock. Ends the run if loop() has used up the time the ESP32 watchdog allows. */
void simSpend(uint64_t us);

/** Stops the firmware and shows the message on the page. */
[[noreturn]] void simCrash(const char *format, ...) __attribute__((format(printf, 1, 2)));
[[noreturn]] void simCrashOutside(const char *file, int line, long long index, long long length);
