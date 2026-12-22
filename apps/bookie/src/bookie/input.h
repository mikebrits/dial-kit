#pragma once

#include "game.h"

namespace bookie {

// Touch targets use half-open rectangles. Integer coordinates
// are the touch controller's reported positions, not rect corner offsets.
enum Target { None = -1, Top, Middle, Bottom, Action };
inline Target hitTest(Stage stage, int x, int y) {
  if (x < 0 || x >= 360 || y < 0 || y >= 360) return None;
  int dx = x - 180, dy = y - 180;
  if (dx * dx + dy * dy > 180 * 180) return None;
  // Extend the action down to the curved rim so a thumb can slide below the label.
  if (x >= 96 && x < 264 && y >= 284) return Action;
  if (stage == Stage::Edit) {
    if (x >= 47 && x < 313 && y >= 99 && y < 276) return Target((y - 99) / 59);
  } else if (x >= 48 && x < 312 && y >= 159 && y < 279) {
    return y < 219 ? Middle : Bottom;
  }
  return None;
}

enum class Refresh { None, Ring, Screen, MoveSecond, MoveThird };

class Controls {
 public:
  static constexpr uint32_t HoldMs = 800;
  static constexpr uint32_t BlankMs = 5 * 60 * 1000;
  const Round &game() const { return round_; }
  bool blanked() const { return blanked_; }
  int holdDegrees() const { return holdDegrees_; }  // -1 hides the ring. At 360° the action fires.

  Refresh sample(uint32_t now, bool down, int x, int y, int32_t clicks = 0) {
    const bool pressed = down && !down_;
    down_ = down;
    if (down || clicks) lastInput_ = now;
    if (blanked_) {
      if (!down && !clicks) return Refresh::None;
      blanked_ = false;
      round_.turn(clicks);  // Keep the first physical click in the editor.
      // A waking contact is never a tap or a hold, even if it stays down.
      return Refresh::Screen;
    }
    if (!down && target_ == None && round_.stage() != Stage::Payouts &&
        now - lastInput_ >= BlankMs) {
      blanked_ = true;
      return Refresh::Screen;
    }

    Refresh change = Refresh::None;
    if (clicks && round_.stage() == Stage::Edit) {
      round_.turn(clicks);
      change = Refresh::Screen;
    }
    if (pressed) {
      target_ = hitTest(round_.stage(), x, y);
      started_ = now;
    }
    if (target_ == None) return change;

    if (!down || hitTest(round_.stage(), x, y) != target_) {
      // Leaving the original hit area cancels a gesture until the next press.
      const Target tap = target_;
      target_ = None;
      if (holdDegrees_ >= 0) {
        holdDegrees_ = -1;
        return change == Refresh::Screen ? change : Refresh::Ring;
      }
      if (down) return change;
      if (tap == Action) round_.reveal();
      else if (round_.stage() == Stage::Edit) round_.select(tap);
      else {
        round_.moveUp(tap);
        return tap == Middle ? Refresh::MoveSecond : Refresh::MoveThird;
      }
      return Refresh::Screen;
    }
    if (target_ != Action || round_.stage() == Stage::Locked) return change;

    const uint32_t elapsed = now - started_;
    if (elapsed >= HoldMs) {
      if (round_.stage() == Stage::Edit) round_.lock();
      else round_.next();
      target_ = None;  // Consume this entire contact, including its release.
      holdDegrees_ = -1;
      return Refresh::Screen;
    }
    const int sweep = elapsed * 360 / HoldMs;
    if (sweep == holdDegrees_) return change;
    holdDegrees_ = sweep;
    return change == Refresh::Screen ? change : Refresh::Ring;
  }

 private:
  Round round_;
  Target target_ = None;
  bool down_ = false;
  bool blanked_ = false;
  int holdDegrees_ = -1;
  uint32_t started_ = 0;
  uint32_t lastInput_ = 0;
};

}  // namespace bookie
