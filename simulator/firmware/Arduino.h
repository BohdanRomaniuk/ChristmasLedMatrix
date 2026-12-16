// The part of the Arduino API a LED sketch can expect, for running it in the browser.
// Time is virtual: it only moves when the simulator, delay() or a transfer to the strip moves it.
#pragma once

#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <string>

typedef uint8_t byte;
typedef bool boolean;
typedef uint16_t word;

// FastLED expects these from every board.
typedef volatile uint32_t RoReg;
typedef volatile uint32_t RwReg;
#define digitalPinToBitMask(P) ( 0 )
#define digitalPinToPort(P) ( 0 )

extern "C" {
uint32_t millis(void);
uint32_t micros(void);
void delay(int ms);
void delayMicroseconds(int us);
void yield(void);
void pinMode(uint8_t pin, uint8_t mode);
}

using std::max;
using std::min;

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define LED_BUILTIN 2
#define A0 0

#define PI 3.1415926535897932384626433832795
#define HALF_PI 1.5707963267948966192313216916398
#define TWO_PI 6.283185307179586476925286766559
#define DEG_TO_RAD 0.017453292519943295769236907684886
#define RAD_TO_DEG 57.295779513082320876798154814105
#define radians(deg) ((deg) * DEG_TO_RAD)
#define degrees(rad) ((rad) * RAD_TO_DEG)
#define sq(x) ((x) * (x))
#define constrain(x, low, high) ((x) < (low) ? (low) : ((x) > (high) ? (high) : (x)))
#define lowByte(w) ((uint8_t)((w) & 0xff))
#define highByte(w) ((uint8_t)((w) >> 8))
#define bitRead(value, bit) (((value) >> (bit)) & 1)
#define bitSet(value, bit) ((value) |= (1UL << (bit)))
#define bitClear(value, bit) ((value) &= ~(1UL << (bit)))
#define bitWrite(value, bit, on) ((on) ? bitSet(value, bit) : bitClear(value, bit))

// Flash memory is ordinary memory here.
#define PROGMEM
#define F(text) text
#define pgm_read_byte(address) (*(const uint8_t *)(address))
#define pgm_read_word(address) (*(const uint16_t *)(address))
#define pgm_read_dword(address) (*(const uint32_t *)(address))
#define pgm_read_float(address) (*(const float *)(address))
#define pgm_read_ptr(address) (*(const void *const *)(address))

long random(long max);
long random(long min, long max);
void randomSeed(unsigned long seed);
long map(long x, long inMin, long inMax, long outMin, long outMax);

inline int analogRead(int) { return (int)random(4096); }
inline int digitalRead(int) { return LOW; }
inline void digitalWrite(int, int) {}
inline void analogWrite(int, int) {}

class String {
 public:
  String(const char *text = "") : s_(text ? text : "") {}
  String(const std::string &text) : s_(text) {}
  explicit String(char c) : s_(1, c) {}
  explicit String(int v) : s_(std::to_string(v)) {}
  explicit String(unsigned v) : s_(std::to_string(v)) {}
  explicit String(long v) : s_(std::to_string(v)) {}
  explicit String(unsigned long v) : s_(std::to_string(v)) {}
  explicit String(double v, int digits = 2) {
    char buffer[64];
    snprintf(buffer, sizeof buffer, "%.*f", digits, v);
    s_ = buffer;
  }

  // Like the real class, reading past the end gives '\0'.
  char operator[](unsigned i) const { return i < s_.size() ? s_[i] : '\0'; }
  char &operator[](unsigned i) {
    static char outside;
    outside = '\0';
    return i < s_.size() ? s_[i] : outside;
  }
  char charAt(unsigned i) const { return (*this)[i]; }
  void setCharAt(unsigned i, char c) { (*this)[i] = c; }
  unsigned length() const { return (unsigned)s_.size(); }
  bool isEmpty() const { return s_.empty(); }
  const char *c_str() const { return s_.c_str(); }
  long toInt() const { return atol(s_.c_str()); }
  float toFloat() const { return (float)atof(s_.c_str()); }
  int indexOf(const String &t, unsigned from = 0) const {
    const size_t at = s_.find(t.s_, from);
    return at == std::string::npos ? -1 : (int)at;
  }
  String substring(unsigned from, unsigned to = ~0u) const {
    return from >= s_.size() || to <= from ? String() : String(s_.substr(from, to - from));
  }
  String &operator+=(const String &t) { s_ += t.s_; return *this; }
  String &operator+=(char c) { s_ += c; return *this; }
  friend String operator+(const String &a, const String &b) { return String(a.s_ + b.s_); }
  bool operator==(const String &t) const { return s_ == t.s_; }
  bool operator!=(const String &t) const { return s_ != t.s_; }

 private:
  std::string s_;
};

// Output appears in the simulator's "Serial output" panel.
class HardwareSerial {
 public:
  void begin(unsigned long) {}
  operator bool() const { return true; }
  int available() { return 0; }
  int read() { return -1; }
  void flush() {}
  size_t write(const char *data, size_t length);
  size_t write(uint8_t c) { return write((const char *)&c, 1); }
  int printf(const char *format, ...) __attribute__((format(printf, 2, 3)));
  size_t print(const char *t) { return write(t, strlen(t)); }
  size_t print(const String &t) { return write(t.c_str(), t.length()); }
  size_t print(char c) { return write(&c, 1); }
  size_t print(double v, int digits = 2) { return print(String(v, digits)); }
  template <typename T> size_t print(T v) { return print(String(v)); }
  size_t println() { return write("\n", 1); }
  template <typename T> size_t println(T v) { return print(v) + println(); }
};
extern HardwareSerial Serial;
