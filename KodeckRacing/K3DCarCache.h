#pragma once
// The chase camera has a fixed position relative to the player. Keep only the
// opaque RGB565 spans of recent player poses. Scenery, shadows, smoke and HUD
// are recomposed every frame. No full-frame copies and no sentinel colour.
namespace K3D {
struct PoseKey {
  int angle, type, track, scale, mode;
  uint16_t paint, rim;
  bool braking, wing, kit, lit, texture, full;
  bool operator==(const PoseKey& k) const {
    return angle == k.angle && type == k.type && track == k.track && scale == k.scale && mode == k.mode && paint == k.paint && rim == k.rim && braking == k.braking && wing == k.wing && kit == k.kit && lit == k.lit && texture == k.texture && full == k.full;
  }
};
template<int Slots, int Words> class SpanCache {
  struct Entry {
    uint16_t* data = nullptr;
    PoseKey key{};
    uint32_t count = 0, stamp = 0;
    int len = 0;
  };
  Entry slots[Slots];
  uint32_t serial = 0;
public:
  SpanCache() = default;
  SpanCache(const SpanCache&) = delete;
  SpanCache& operator=(const SpanCache&) = delete;
  ~SpanCache() {
    for (auto& s : slots) free(s.data);
  }
  template<class G> bool restore(const PoseKey& k, G& g, int dx = 0, int dy = 0) {
    for (auto& s : slots)
      if (s.len && s.key == k) {
        s.stamp = ++serial;
        for (int i = 0; i < s.len;) {
          int x = s.data[i++], y = s.data[i++], n = s.data[i++];
          meshRow(g, x + dx, y + dy, n, s.data + i, 0);
          i += n;
        }
        meshCount(g, s.count, 0);
        return true;
      }
    return false;
  }
  bool store(const PoseKey& k, const DepthTile& t, uint32_t count) {
    Entry* e = slots;
    for (auto& s : slots)
      if (s.stamp < e->stamp) e = &s;
    if (!e->data) {
#ifdef ARDUINO_ARCH_ESP32
      uint32_t caps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;
      if (heap_caps_get_free_size(caps) > 2u * 1024u * 1024u + Words * 2)
        e->data = static_cast<uint16_t*>(heap_caps_malloc(Words * 2, caps));
#else
      e->data = static_cast<uint16_t*>(malloc(Words * 2));
#endif
      if (!e->data) return false;
    }
    int w = 0;
    e->len = 0;
    for (int y = 0; y < t.h; y++) {
      int off = y * t.w, x = 0;
      while (x < t.w) {
        if (!t.depth[off + x]) {
          ++x;
          continue;
        }
        int start = x;
        while (x < t.w && t.depth[off + x]) ++x;
        int n = x - start;
        if (w + 3 + n > Words) return false;
        e->data[w++] = t.x + start;
        e->data[w++] = t.y + y;
        e->data[w++] = n;
        memcpy(e->data + w, t.pixels + off + start, n * 2);
        w += n;
      }
    }
    e->len = w;
    e->count = count;
    e->key = k;
    e->stamp = ++serial;
    return w > 0;
  }
};
using CarCache = SpanCache<12, 16384>;
}
