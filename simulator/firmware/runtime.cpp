// Clock, random numbers, Serial and error reporting behind Arduino.h.
#include "runtime.h"

#include "Arduino.h"

#define HOST_IMPORT(name) extern "C" __attribute__((import_module("env"), import_name(#name)))
HOST_IMPORT(serial_write) void hostSerialWrite(const char *data, size_t length);
HOST_IMPORT(crash) void hostCrash(const char *message, size_t length);  // throws in JavaScript

uint64_t simMicros = 0;
bool simInLoop = false;
uint64_t simLoopStart = 0;

static const uint64_t WATCHDOG_US = 5000000;  // CONFIG_ESP_TASK_WDT_TIMEOUT_S

void simCrash(const char *format, ...) {
  static char message[512];
  va_list args;
  va_start(args, format);
  vsnprintf(message, sizeof message, format, args);
  va_end(args);
  hostCrash(message, strlen(message));
  __builtin_trap();
}

void simCrashOutside(const char *file, int line, long long index, long long length) {
  simCrash("%s, line %d: index %lld is outside the array, which has %lld elements (0-%lld). "
           "The ESP32 does not check this and would damage other data in memory.", file, line, index, length, length - 1);
}

void simSpend(uint64_t us) {
  simMicros += us;
  if (simInLoop && simMicros - simLoopStart > WATCHDOG_US) {
    simCrash("loop() ran for more than 5 seconds without returning. The ESP32 watchdog restarts the board at this point.");
  }
}

extern "C" {
uint32_t millis(void) { return (uint32_t)(simMicros / 1000); }
// Reading the clock takes a moment. Without that, `while (micros() - start < n);` would never end.
uint32_t micros(void) { simSpend(2); return (uint32_t)simMicros; }
void delay(int ms) { if (ms > 0) simSpend((uint64_t)ms * 1000); }
void delayMicroseconds(int us) { if (us > 0) simSpend(us); }
void yield(void) {}
__attribute__((weak)) void pinMode(uint8_t, uint8_t) {}  // newer versions of FastLED bring their own
}

// ---------- random ----------
static uint32_t randomState = 1;
void randomSeed(unsigned long seed) { if (seed) randomState = (uint32_t)seed; }
static uint32_t nextRandom() {  // xorshift32
  randomState ^= randomState << 13;
  randomState ^= randomState >> 17;
  randomState ^= randomState << 5;
  return randomState;
}
long random(long max) { return max <= 0 ? 0 : (long)(nextRandom() % (uint32_t)max); }
long random(long min, long max) { return min >= max ? min : min + random(max - min); }

long map(long x, long inMin, long inMax, long outMin, long outMax) {
  return inMax == inMin ? -1 : (x - inMin) * (outMax - outMin) / (inMax - inMin) + outMin;
}

// ---------- Serial ----------
HardwareSerial Serial;
size_t HardwareSerial::write(const char *data, size_t length) {
  hostSerialWrite(data, length);
  return length;
}
int HardwareSerial::printf(const char *format, ...) {
  char buffer[256];
  va_list args;
  va_start(args, format);
  const int length = vsnprintf(buffer, sizeof buffer, format, args);
  va_end(args);
  if (length > 0) write(buffer, std::min((size_t)length, sizeof buffer - 1));
  return length;
}

// ---------- checks the compiler adds to the sketch ----------
// See -fsanitize in tools/build-firmware.mjs. Layouts are fixed by Clang (compiler-rt/lib/ubsan).
struct SourceLocation { const char *file; uint32_t line; uint32_t column; };
struct TypeDescriptor { uint16_t kind; uint16_t info; char name[1]; };
struct OutOfBounds { SourceLocation at; const TypeDescriptor *array; const TypeDescriptor *index; };
struct MissingReturn { SourceLocation at; };
struct Overflow { SourceLocation at; const TypeDescriptor *type; };

extern "C" {
[[noreturn]] void __ubsan_handle_out_of_bounds_abort(const OutOfBounds *data, uintptr_t value) {
  // The index arrives as 32 raw bits; its type says how many of them count and whether it is signed.
  const bool isSigned = data->index->info & 1;
  const unsigned bits = 1u << (data->index->info >> 1);
  long long index = (uint32_t)value;
  if (bits < 32) index &= (1ll << bits) - 1;
  if (isSigned && bits <= 32 && (index >> (bits - 1)) & 1) index -= 1ll << bits;
  // The type is named like 'unsigned char [45][10]'; this check is about the first dimension.
  const char *length = strchr(data->array->name, '[');
  simCrashOutside(data->at.file, (int)data->at.line, index, length ? atoll(length + 1) : 0);
}
[[noreturn]] void __ubsan_handle_missing_return(const MissingReturn *data) {
  simCrash("%s, line %u: this function can end without returning a value. On the ESP32 the result is random.",
           data->at.file, (unsigned)data->at.line);
}
[[noreturn]] void __ubsan_handle_divrem_overflow_abort(const Overflow *data, uintptr_t, uintptr_t) {
  simCrash("%s, line %u: division by zero. The ESP32 restarts here.", data->at.file, (unsigned)data->at.line);
}
}
