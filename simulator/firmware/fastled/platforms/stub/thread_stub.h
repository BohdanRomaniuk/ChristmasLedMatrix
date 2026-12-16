// Used instead of FastLED's own header, which expects threads because <pthread.h> exists. WebAssembly has
// the header but no threads. The functions are for code in FastLED that the simulator never runs.
#pragma once
#include "platforms/stub/thread_stub_noop.h"

namespace fl { namespace platforms { namespace this_thread {
template <class Duration> void sleep_for(const Duration &) {}
}}}  // namespace fl::platforms::this_thread

namespace std { namespace this_thread {
template <class Duration> void sleep_for(const Duration &) {}
}}  // namespace std::this_thread
