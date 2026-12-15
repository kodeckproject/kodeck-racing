#pragma once
#include <stdint.h>
#if !defined(ARDUINO_ARCH_ESP32)
#include <chrono>
#endif
// Inclusive elapsed cycles on each executing core. Interrupts/preemption may
// contribute; these are not retired instruction counts. Never sum them as FPS.
namespace K3Cycle {
enum Stage { Sky,
             RoadPrep,
             RoadDraw,
             Props,
             Vertices,
             FaceSetup,
             Raster,
             Composite,
             Count };
struct Frame {
  uint32_t core[2][Count]{};
};
inline Frame& frame() {
  static Frame f;
  return f;
}
inline bool& active() {
  static bool b = false;
  return b;
}
inline bool& enabled() {
  static bool b = false;
  return b;
}
inline void begin(bool race) {
  active() = enabled() && race;
  if (active()) frame() = Frame{};
}
inline void end() {
  active() = false;
}
#if !defined(ARDUINO_ARCH_ESP32)
inline unsigned& hostCore() {
  static thread_local unsigned c = 0;
  return c;
}
#endif
inline unsigned core() {
#if defined(ARDUINO_ARCH_ESP32)
  return unsigned(xPortGetCoreID()) & 1u;
#else
  return hostCore();
#endif
}
inline uint32_t now() {
#if defined(__XTENSA__) && defined(ARDUINO_ARCH_ESP32)
  return ESP.getCycleCount();
#elif !defined(ARDUINO_ARCH_ESP32)
  return uint32_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
#else
  return 0;
#endif
}
inline uint32_t delta(uint32_t first, uint32_t last) {
  return last - first;
}
struct Scope {
  Stage stage;
  unsigned cpu = 0;
  uint32_t start = 0;
  bool running;
  explicit Scope(Stage s)
    : stage(s), running(active()) {
    if (running) {
      cpu = core();
      start = now();
    }
  }
  void stop() {
    if (running) {
      uint32_t finish = now();
      if (core() == cpu) frame().core[cpu][stage] += delta(start, finish);
      running = false;
    }
  }
  ~Scope() {
    stop();
  }
  Scope(const Scope&) = delete;
  Scope& operator=(const Scope&) = delete;
};
struct Window {
  static constexpr unsigned Capacity = 32;
  Frame data[Capacity]{};
  unsigned next = 0, count = 0;
  void clear() {
    next = count = 0;
  }
  void add(const Frame& f) {
    data[next] = f;
    next = (next + 1) % Capacity;
    if (count < Capacity) ++count;
  }
  Frame average() const {
    Frame f;
    if (!count) return f;
    for (unsigned c = 0; c < 2; c++)
      for (unsigned s = 0; s < Count; s++) {
        uint64_t total = 0;
        for (unsigned i = 0; i < count; i++) total += data[i].core[c][s];
        f.core[c][s] = uint32_t(total / count);
      }
    return f;
  }
};
}
