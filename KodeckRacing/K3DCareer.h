#pragma once
#include <stdint.h>
namespace K3Career {
struct Cup {
  const char* name;
  int count;
  int tracks[3];
  int target;
  int bonus;
};
inline const Cup& cup(int i) {
  static const Cup cups[] = { { "ROOKIE CUP", 2, { 0, 0, 0 }, 10, 450 }, { "DESERT TOUR", 3, { 1, 0, 1 }, 18, 850 }, { "WORLD SERIES", 3, { 2, 1, 0 }, 24, 1500 } };
  return cups[i];
}
inline int pointsFor(int pos) {
  static const int p[] = { 12, 9, 7, 5, 4, 3, 2, 1 };
  return p[pos >= 1 && pos <= 8 ? pos - 1 : 7];
}
inline const char* difficultyName(int d) {
  return d == 0 ? "EASY" : d == 2 ? "HARD"
                                  : "NORMAL";
}
inline float aiScale(int d) {
  return d == 0 ? .86f : d == 2 ? 1.12f
                                : 1.f;
}
inline int rewardFor(int base, int d) {
  return base * (d == 0 ? 80 : d == 2 ? 125
                                      : 100)
         / 100;
}
struct Result {
  int points, total, bonus;
  bool ended, passed, firstClear;
};
struct Progress {
  int cleared = 0, selected = 0, stage = 0, points = 0, difficulty = 1;
  bool unlocked(int i) const {
    return i >= 0 && i < 3 && (i == 0 || (cleared & (1 << (i - 1))));
  }
  int track() const {
    return cup(selected).tracks[stage];
  }
  bool choose(int dir) {
    if (stage) return false;
    for (int n = 1; n <= 3; n++) {
      int next = (selected + dir * n + 6) % 3;
      if (unlocked(next)) {
        bool changed = next != selected;
        selected = next;
        return changed;
      }
    }
    return false;
  }
  bool setDifficulty(int dir) {
    if (stage) return false;
    difficulty = (difficulty + dir + 3) % 3;
    return true;
  }
  int pack() const {
    return cleared | (selected << 3) | (stage << 5) | (points << 7) | (difficulty << 13);
  }
  void load(int32_t v) {
    if (v < 0) return;
    cleared = v & 7;
    if (!(cleared & 1)) cleared = 0;
    else if (!(cleared & 2)) cleared &= 1;
    selected = (v >> 3) & 3;
    if (!unlocked(selected)) selected = 0;
    stage = (v >> 5) & 3;
    points = (v >> 7) & 63;
    difficulty = (v >> 13) & 3;
    if (difficulty > 2) difficulty = 1;
    if (stage >= cup(selected).count || points > stage * 12 || (stage && points < stage)) { stage = points = 0; }
  }
  Result finish(int rank) {
    int p = pointsFor(rank);
    points += p;
    ++stage;
    Result r{ p, points, 0, false, false, false };
    const auto& c = cup(selected);
    if (stage >= c.count) {
      r.ended = true;
      r.passed = points >= c.target;
      if (r.passed && !(cleared & (1 << selected))) {
        cleared |= 1 << selected;
        r.firstClear = true;
        r.bonus = rewardFor(c.bonus, difficulty);
      }
      stage = points = 0;
    }
    return r;
  }
};
}
