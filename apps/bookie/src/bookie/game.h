#pragma once

#include <array>
#include <cstdint>

namespace bookie {

using Trio = std::array<int, 3>;
enum class Stage { Edit, Locked, Payouts };

struct Awards {
  Trio chips;  // Indexed by finishing place, unlike the offers.
  int kept;
};

inline Awards settle(const Trio &locked, const Trio &order) {
  const int first = locked[order[0]];
  const int second = 10 - locked[order[1]];
  return {{first, second, 0}, 16 - first - second};
}

class Round {
 public:
  Stage stage() const { return stage_; }
  int active() const { return active_; }
  const Trio &offers() const { return offers_; }
  const Trio &order() const { return order_; }
  Awards payouts() const { return settle(offers_, order_); }

  void select(int id) {
    if (stage_ != Stage::Edit || id < 0 || id >= 3 || id == active_) return;
    protected_ = edited_;
    base_ = offers_;
    active_ = id;
  }

  void turn(int32_t clicks) {
    if (stage_ != Stage::Edit || !clicks) return;
    // Reduce the signed delta first, including at INT32_MIN and INT32_MAX.
    const int target = 2 + (offers_[active_] - 2 + clicks % 7 + 7) % 7;
    offers_ = base_;
    const int step = target > offers_[active_] ? 1 : -1;
    while (offers_[active_] != target) {
      int a = (active_ + 1) % 3;
      int b = (active_ + 2) % 3;
      const int limit = step > 0 ? 2 : 8;
      // At least one other player has room, since all three add to 15.
      const bool preferB = protected_ == a ||
          (protected_ != b && step * (offers_[b] - offers_[a]) > 0);
      int other = offers_[a] == limit || (offers_[b] != limit && preferB) ? b : a;
      offers_[active_] += step;
      offers_[other] -= step;
    }
    edited_ = target == base_[active_] ? protected_ : active_;
  }

  void lock() {
    // Offers become immutable for the rest of this round.
    if (stage_ == Stage::Edit) stage_ = Stage::Locked;
  }
  void moveUp(int row) {
    if (stage_ != Stage::Edit && (row == 1 || row == 2))
      std::swap(order_[row - 1], order_[row]);
  }
  void reveal() {
    if (stage_ == Stage::Locked) stage_ = Stage::Payouts;
  }
  void next() {
    if (stage_ == Stage::Payouts) *this = Round{};
  }

 private:
  Stage stage_ = Stage::Edit;
  Trio offers_{5, 5, 5};
  Trio base_ = offers_;
  Trio order_{0, 1, 2};
  int active_ = 0;
  int edited_ = -1;
  int protected_ = -1;
};

}  // namespace bookie
