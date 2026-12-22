#include "link.h"
#include "model.h"
#include <cassert>
#include <climits>
#include <cstdio>
#include <cstring>

int main() {
  Scores dial, browser;
  char reply[96];
  auto request = [&](const char *line) {
    assert(dial.exchange(line, reply, sizeof(reply)));
    assert(browser.restore(reply));
    assert(dial.player == browser.player);
    for (int i = 0; i < 2; ++i) assert(dial.count[i] == browser.count[i]);
  };
  dial.apply(17, -1, -1);
  request("DK1 cat 0 -1 -1");
  assert(browser.count[0] == 17);
  request("DK1 cat -4 -1 -1");
  request("DK1 cat 0 180 80");
  request("DK1 cat 42 -1 -1");
  assert(browser.player == 1 && browser.count[1] == 42 && browser.count[0] == 13);
  dial.apply(INT_MAX, -1, -1);
  request("DK1 cat 0 -1 -1");
  assert(browser.count[1] == 999);
  request("DK1 cat 0 180 276");
  assert(browser.count[1] == 0 && browser.count[0] == 13);
  dial.apply(INT_MIN, -1, -1);
  assert(!dial.exchange("DK1 dog 1 -1 -1", reply, sizeof(reply)));
  assert(!dial.exchange("DK1 cat 1 360 12", reply, sizeof(reply)));
  assert(!dial.exchange("DK1 cat 1000 -1 -1", reply, sizeof(reply)));
  assert(!browser.restore("DK1 cat 2 4 4"));
  assert(!browser.restore("DK1 cat 1 7 -2"));
  assert(!browser.restore("DK1 cat 0 1 2!"));
  assert(browser.player == 1 && browser.count[1] == 0);
  dial::LineReader line;
  for (int i = 0; i < 200; ++i) assert(!line.push('x'));
  assert(!line.push('\n'));
  for (char ch : "DK1 cat 0 -1 -1") if (ch) assert(!line.push(ch));
  assert(line.push('\n'));
  request(line.data);
  std::puts("PASS USB sync, physical and browser inputs, snapshots and invalid messages");
}
