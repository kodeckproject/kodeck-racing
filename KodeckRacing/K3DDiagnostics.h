#pragma once
#include <stdint.h>
// Fixed-memory, 60-frame rolling window. All durations in microseconds.
namespace K3Diag {
struct Sample {
  uint32_t logic, present, world, triangles, sky, road, car, tex, blit, scale, parallel, dmaWait, dmaCopy, dmaSubmit, async, skyHit, raw, flip, block, env, prep, project, roadSplit;
  Sample(uint32_t l = 0, uint32_t p = 0, uint32_t w = 0, uint32_t t = 0, uint32_t sk = 0, uint32_t rd = 0, uint32_t ca = 0, uint32_t tx = 0, uint32_t bl = 0, uint32_t sc = 0, uint32_t pr = 0, uint32_t dw = 0, uint32_t dc = 0, uint32_t ds = 0, uint32_t as = 0, uint32_t sh = 0, uint32_t rw = 0, uint32_t fl = 0, uint32_t bk = 0, uint32_t en = 0, uint32_t pp = 0, uint32_t pj = 0, uint32_t rs = 0)
    : logic(l), present(p), world(w), triangles(t), sky(sk), road(rd), car(ca), tex(tx), blit(bl), scale(sc), parallel(pr), dmaWait(dw), dmaCopy(dc), dmaSubmit(ds), async(as), skyHit(sh), raw(rw), flip(fl), block(bk), env(en), prep(pp), project(pj), roadSplit(rs) {}
};
struct Window {
  static constexpr unsigned Capacity = 60;
  Sample data[Capacity]{};
  unsigned next = 0, count = 0;
  void clear() {
    next = count = 0;
  }
  void add(Sample s) {
    data[next] = s;
    next = (next + 1) % Capacity;
    if (count < Capacity) ++count;
  }
  Sample average() const {
    if (!count) return {};
    uint64_t a[23]{};
    for (unsigned i = 0; i < count; i++) {
      const auto& s = data[i];
      a[0] += s.logic;
      a[1] += s.present;
      a[2] += s.world;
      a[3] += s.triangles;
      a[4] += s.sky;
      a[5] += s.road;
      a[6] += s.car;
      a[7] += s.tex;
      a[8] += s.blit;
      a[9] += s.scale;
      a[10] += s.parallel;
      a[11] += s.dmaWait;
      a[12] += s.dmaCopy;
      a[13] += s.dmaSubmit;
      a[14] += s.async;
      a[15] += s.skyHit;
      a[16] += s.raw;
      a[17] += s.flip;
      a[18] += s.block;
      a[19] += s.env;
      a[20] += s.prep;
      a[21] += s.project;
      a[22] += s.roadSplit;
    }
    return { uint32_t(a[0] / count), uint32_t(a[1] / count), uint32_t(a[2] / count), uint32_t(a[3] / count), uint32_t(a[4] / count), uint32_t(a[5] / count), uint32_t(a[6] / count), uint32_t(a[7] / count), uint32_t(a[8] / count), uint32_t(a[9] / count), uint32_t(a[10] / count), uint32_t(a[11] / count), uint32_t(a[12] / count), uint32_t(a[13] / count), uint32_t(a[14] / count), uint32_t(a[15] / count), uint32_t(a[16] / count), uint32_t(a[17] / count), uint32_t(a[18] / count), uint32_t(a[19] / count), uint32_t(a[20] / count), uint32_t(a[21] / count), uint32_t(a[22] / count) };
  }
  // Nearest rank over the last 60 race frames. Calculated on the diagnostics page only.
  uint32_t p95() const {
    if (!count) return 0;
    uint32_t values[Capacity];
    for (unsigned i = 0; i < count; i++) {
      uint32_t t = data[i].logic + data[i].present;
      unsigned j = i;
      while (j && values[j - 1] > t) {
        values[j] = values[j - 1];
        --j;
      }
      values[j] = t;
    }
    return values[(95 * count + 99) / 100 - 1];
  }
  uint32_t worst() const {
    uint32_t v = 0;
    for (unsigned i = 0; i < count; i++) {
      uint32_t t = data[i].logic + data[i].present;
      if (t > v) v = t;
    }
    return v;
  }
};
}
