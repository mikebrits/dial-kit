#include "input.h"
#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdio>
#include <set>

using namespace bookie;

static void checkSplit(const Trio &split) {
  assert(split[0] + split[1] + split[2] == 15);
  for (int n : split) assert(n >= 2 && n <= 8);
}

// Drive actual editor selections, including splits where A was never edited.
static Round prepare(int a, int b) {
  Round game;
  const int first = a != 5 ? 0 : 1, second = 1 - first;
  game.select(first);
  game.turn((first == 0 ? a : b) - 5);
  game.select(second);
  game.turn((second == 0 ? a : b) - game.offers()[second]);
  assert((game.offers() == Trio{a, b, 15 - a - b}));
  return game;
}

static void pricing() {
  Round r;
  assert(r.active() == 0 && r.stage() == Stage::Edit);
  assert((r.offers() == Trio{5, 5, 5}));
  r.turn(-3);
  assert((r.offers() == Trio{2, 7, 6}));
  r.select(1);
  r.turn(1);
  assert((r.offers() == Trio{2, 8, 5}));
  r.select(1);
  r.turn(-1);
  assert((r.offers() == Trio{2, 7, 6}));
  r.turn(2);  // 7 -> 8 -> 2, A must move when C runs out of room
  assert((r.offers() == Trio{5, 2, 8}));
  r.turn(-1);
  assert((r.offers() == Trio{2, 8, 5}));
  r.turn(-1);
  r.select(2);
  r.turn(1);  // A remains protected when B returns to its base.
  assert((r.offers() == Trio{2, 6, 7}));

  for (int id = 0; id < 3; ++id) {
    for (int sign : {-1, 1}) {
      Round g;
      g.select(id);
      g.turn(sign);
      assert(g.offers()[id] == 5 + sign && g.offers()[(id + 1) % 3] == 5 - sign);
      g.turn(6 * sign);
      assert((g.offers() == Trio{5, 5, 5}));
      g.turn(sign * 3);
      g.turn(sign);
      assert(g.offers()[id] == (sign == 1 ? 2 : 8));
      g.turn(-sign);
      assert(g.offers()[id] == 5 + sign * 3);
    }
  }

  for (int clicks : {INT_MIN, -1000001, -28, 0, 7, 9999999, INT_MAX}) {
    Round large, small;
    large.turn(clicks);
    small.turn(clicks % 7);
    assert(large.offers() == small.offers());
  }
  puts("PASS pricing, cyclic ties, protected offers, reversals, wrap and extreme signed batches");
}

static void allRounds() {
  // Six alternating adjacent swaps form a cycle through all six permutations.
  constexpr int arrows[] = {2, 1, 2, 1, 2, 1};
  constexpr int expected[][3] = {{2,2,12}, {2,5,9}, {5,8,3}, {5,2,9}, {8,5,3}, {8,8,0}};
  int allocations = 0, payouts = 0, minKept = 16, maxKept = 0;
  for (int a = 2; a <= 8; ++a) for (int b = 2; b <= 8; ++b) {
    const int c = 15 - a - b;
    if (c < 2 || c > 8) continue;
    ++allocations;
    Round game = prepare(a, b);
    const Trio locked = game.offers();
    checkSplit(locked);
    for (int id = 0; id < 3; ++id) {
      Round editor = game;
      editor.select(id);
      for (int sign : {-1, 1}) {
        Round single = editor;
        for (int count = 1; count <= 14; ++count) {
          single.turn(sign);
          checkSplit(single.offers());
          Round batch = editor;
          batch.turn(count * sign);
          assert(batch.offers() == single.offers());
          assert(single.offers()[id] == 2 + (locked[id] - 2 + count * sign + 14) % 7);
          if (count % 7 == 0) assert(single.offers() == locked);
          batch.select(id);
          batch.turn(-count * sign);
          assert(batch.offers() == locked);
        }
      }
    }
    game.lock();
    game.next();
    assert(game.stage() == Stage::Locked);
    std::set<Trio> visited;
    Trio order{0, 1, 2};
    for (int i = 0; i < 6; ++i) {
      assert(game.order() == order && visited.insert(order).second);
      game.select(0);
      game.turn(-1);
      game.moveUp(0);
      assert(game.order() == order && game.offers() == locked);
      Round result = game;
      result.reveal();
      const auto amounts = result.payouts();
      assert(result.stage() == Stage::Payouts);
      assert(amounts.chips[0] == locked[order[0]]);
      assert(amounts.chips[1] == 10 - locked[order[1]]);
      assert(amounts.chips[2] == 0);
      assert(amounts.kept >= 0 && amounts.kept <= 12);
      int pot = amounts.kept;
      for (int chips : amounts.chips) { assert(chips >= 0); pot += chips; }
      assert(pot == 16);
      minKept = std::min(minKept, amounts.kept);
      maxKept = std::max(maxKept, amounts.kept);
      if (a == 5 && b == 5)
        assert((amounts.chips == Trio{5,5,0} && amounts.kept == 6));
      if (a == 2 && b == 8)
        assert(amounts.chips[0] == expected[i][0] && amounts.chips[1] == expected[i][1]
               && amounts.kept == expected[i][2]);
      ++payouts;

      // Correct this finish through every other order without unlocking.
      std::set<Trio> corrections;
      for (int arrow : arrows) {
        result.select(1);
        result.turn(1);
        result.lock();
        result.moveUp(arrow);
        assert(result.offers() == locked && result.stage() == Stage::Payouts);
        assert(corrections.insert(result.order()).second);
        assert(result.payouts().chips[0] == locked[result.order()[0]]);
        assert(result.payouts().chips[1] == 10 - locked[result.order()[1]]);
        assert(result.payouts().kept == 6 - locked[result.order()[0]] + locked[result.order()[1]]);
      }
      assert(result.order() == order);
      game.moveUp(arrows[i]);
      std::swap(order[arrows[i]], order[arrows[i]-1]);
    }
  }
  assert(allocations == 37 && payouts == 222 && minKept == 0 && maxKept == 12);
  puts("PASS 37 allocations, 222 payouts, all six example finishes, 1332 live corrections");
}

static void gestures() {
  Controls ctrl;
  uint32_t t = UINT32_MAX - 2000;
  auto send = [&](uint32_t delta, bool down, int x, int y, int clicks = 0) {
    return ctrl.sample(t += delta, down, x, y, clicks);
  };
  auto tap = [&](int x, int y) {
    send(5, true, x, y);
    send(25, false, 0, 0);
  };
  auto shortHold = [&]() {
    send(5, true, 115, 300);
    send(400, true, 175, 311);
    assert(ctrl.holdDegrees() == 180);
    send(399, true, 175, 311);
    assert(ctrl.holdDegrees() == 359);
    send(1, false, 0, 0);
    assert(ctrl.holdDegrees() == -1);
  };
  auto hold = [&]() {
    send(5, true, 150, 300);
    send(799, true, 157, 318);
    assert(ctrl.holdDegrees() == 359);
    send(1, true, 157, 318);
    assert(ctrl.holdDegrees() == -1);
    send(2000, true, 157, 318);
    send(5, false, 0, 0);
  };
  const auto &g = ctrl.game();
  send(5, false, 0, 0, -3);
  tap(50, 187);
  send(5, false, 0, 0, 1);
  assert((g.offers() == Trio{2,8,5}));
  shortHold();
  assert(g.stage() == Stage::Edit);
  send(1, true, 152, 295);
  send(700, true, 271, 300);
  send(100, true, 152, 295);
  send(1, false, 0, 0);
  assert(g.stage() == Stage::Edit && ctrl.holdDegrees() == -1);
  send(Controls::BlankMs, false, 0, 0);
  assert(ctrl.blanked());
  tap(180, 128);
  assert(!ctrl.blanked() && g.active() == 1);
  hold();
  assert(g.stage() == Stage::Locked);
  tap(117, 125);
  assert((g.order() == Trio{0,1,2}));
  send(1, true, 284, 249, 5);
  send(3000, true, 284, 249);
  send(5, false, 0, 0);
  assert((g.order() == Trio{0,2,1}));
  send(Controls::BlankMs, false, 0, 0);
  assert(ctrl.blanked());
  tap(167, 298);
  assert(!ctrl.blanked() && g.stage() == Stage::Locked);
  assert((g.order() == Trio{0,2,1}));
  tap(167, 298);
  assert(g.stage() == Stage::Payouts && g.payouts().kept == 9);
  send(1, false, 0, 0, 12);
  tap(48, 219);
  assert(g.payouts().kept == 12);
  tap(311, 159);
  assert((g.payouts().chips == Trio{8,8,0} && g.payouts().kept == 0));
  send(Controls::BlankMs * 2, false, 0, 0);
  assert(!ctrl.blanked());
  shortHold();
  assert(g.stage() == Stage::Payouts && (g.offers() == Trio{2,8,5}));
  hold();
  assert(g.stage() == Stage::Edit && g.active() == 0);
  assert((g.order() == Trio{0,1,2} && g.offers() == Trio{5,5,5}));
  hold();
  tap(130, 310);
  assert(g.payouts().kept == 6);
  Controls rollover;
  rollover.sample(UINT32_MAX - 500, true, 120, 315);
  rollover.sample(299, true, 120, 315);
  assert(rollover.game().stage() == Stage::Locked);
  puts("PASS full touch rounds, short holds, 800 ms, drag cancel, release consumption, blanking, rollover");
}

static void geometry() {
  for (Stage stage : {Stage::Edit, Stage::Locked, Stage::Payouts}) {
    for (int y = -1; y <= 360; ++y) for (int x = -1; x <= 360; ++x) {
      Target expected = None;
      if (x >= 96 && x < 264 && y >= 284 && y < 360) expected = Action;
      if (stage == Stage::Edit && x >= 47 && x < 313) {
        for (int i = 0; i < 3; ++i)
          if (y >= 98.5 + i * 59 && y < 157.5 + i * 59) expected = Target(i);
      }
      if (stage != Stage::Edit && x >= 48 && x < 312 && y >= 159 && y < 279)
        expected = y < 219 ? Middle : Bottom;
      if ((x - 180)*(x - 180) + (y - 180)*(y - 180) > 180*180) expected = None;
      assert(hitTest(stage, x, y) == expected);
    }
  }
  puts("PASS full circular hit map on all three screens");
}

int main() {
  pricing();
  allRounds();
  gestures();
  geometry();
}
