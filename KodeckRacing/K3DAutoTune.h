#pragma once
#include <stdint.h>
// No rendering, allocation or I/O here. Each candidate gets the same 3-pose
// sequence: 6 warm-up frames, then 12 scored frames. DMA is a second pass.
namespace K3Auto {
struct Choice {
  uint8_t raster, dma;
  bool env, road, block, opt;
  Choice(int r = 1, int d = 1, bool e = true, bool p = false, bool b = true, bool o = true)
    : raster(r), dma(d), env(e), road(p), block(b), opt(o) {}
  bool operator==(const Choice& c) const {
    return raster == c.raster && dma == c.dma && env == c.env && road == c.road && block == c.block && opt == c.opt;
  }
};
struct Tune {
  enum { Warmup = 6,
         Measured = 12,
         Frames = Warmup + Measured,
         Capacity = 28 };
  Choice original, best, renderBest, candidates[Capacity];
  uint32_t baselineUs = 0, bestUs = 0, renderBestUs = 0;
  uint64_t sum = 0;
  uint32_t low = 0xffffffffu, high = 0;
  unsigned index = 0, count = 0, frame = 0;
  bool running = false, complete = false, dmaPhase = false, valid = true;
  void add(Choice c) {
    for (unsigned i = 0; i < count; i++)
      if (candidates[i] == c) return;
    if (count < Capacity) candidates[count++] = c;
  }
  void begin(Choice base, bool nativeResolution) {
    *this = Tune{};
    original = best = renderBest = base;
    running = true;
    add(base);
    // Do not change the visual quality, effects, track, resolution or persistent cap.
    // FLOAT is included only when it was the user's current reference.
    for (int r = 1; r <= 3; r++)
      for (int e = 0; e < 2; e++)
        for (int p = 0; p < (nativeResolution ? 2 : 1); p++) {
          if (r == 3) {
            for (int b = 0; b < 2; b++)
              for (int o = 0; o < 2; o++) add(Choice(r, base.dma, e, p, b, o));
          } else add(Choice(r, base.dma, e, p, base.block, base.opt));
        }
  }
  Choice current() const {
    return index < count ? candidates[index] : best;
  }
  unsigned pose() const {
    return frame % 3;
  }
  void clearFrames() {
    frame = 0;
    sum = 0;
    low = 0xffffffffu;
    high = 0;
    valid = true;
  }
  // Score is trimmed mean of complete frame intervals, not reciprocal FPS.
  // Ignore candidate DMA modes which actually fell back. The baseline still
  // reports observed performance, even if its requested DMA was unavailable.
  bool sample(uint32_t us, bool actualDMA) {
    if (!running) return false;
    if (frame >= Warmup) {
      sum += us;
      if (us < low) low = us;
      if (us > high) high = us;
      valid = valid && actualDMA && us > 0;
    }
    if (++frame < Frames) return false;
    const uint32_t score = uint32_t((sum - low - high) / (Measured - 2));
    if (index == 0) baselineUs = score;
    if (!dmaPhase && score && (!renderBestUs || uint64_t(score) * 100 < uint64_t(renderBestUs) * 99)) {
      renderBest = current();
      renderBestUs = score;
    }
    // 1% hysteresis protects against switching for measurement noise.
    if (valid && (!bestUs || uint64_t(score) * 100 < uint64_t(bestUs) * 99)) {
      best = current();
      bestUs = score;
    }
    ++index;
    clearFrames();
    if (index == count && !dmaPhase) {
      dmaPhase = true;
      const Choice winner = bestUs ? best : renderBest;
      // FLIP remains an explicit opt-in (only compare it if it was selected).
      for (int d = 0; d <= (original.dma == 2 ? 2 : 1); d++) {
        Choice c = winner;
        c.dma = d;
        add(c);
      }
    }
    if (index >= count) {
      running = false;
      complete = true;
    }
    return true;
  }
};
}
