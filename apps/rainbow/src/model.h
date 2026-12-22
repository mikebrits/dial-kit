#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>

// Change this identifier when changing the wire format. All state belongs
// to the device. Both physical and remote actions use apply().
struct Scores {
  int player = 0;
  int count[2] = {0, 0};

  void apply(int32_t clicks, int x, int y) {
    int &value = count[player];
    const int64_t next = int64_t(value) + clicks;
    value = next < 0 ? 0 : next > 999 ? 999 : int(next);
    if (x >= 106 && x < 254 && y >= 250 && y < 302) value = 0;
    if (x >= 112 && x < 248 && y >= 40 && y < 146) player ^= 1;
  }

  bool exchange(const char *line, char *out, size_t capacity) {
    int clicks, x, y;
    char tail;
    if (std::sscanf(line, "DK1 cat %7d %5d %5d%c", &clicks, &x, &y, &tail) != 3)
      return false;
    if (clicks < -999 || clicks > 999 ||
        !((x == -1 && y == -1) || (x >= 0 && x < 360 && y >= 0 && y < 360)))
      return false;
    apply(clicks, x, y);
    std::snprintf(out, capacity, "DK1 cat %d %d %d", player, count[0], count[1]);
    return true;
  }

  bool restore(const char *line) {
    int p, a, b;
    char tail;
    if (std::sscanf(line, "DK1 cat %1d %3d %3d%c", &p, &a, &b, &tail) != 3 ||
        p < 0 || p > 1 || a < 0 || b < 0) return false;
    player = p;
    count[0] = a;
    count[1] = b;
    return true;
  }
};
