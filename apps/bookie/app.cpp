#include "dial.h"
#include "src/bookie/view.h"

namespace app {
static bookie::Controls controls;
static bookie::View view{controls};

const char *name() { return "Blind Bookie"; }
void begin() { view.attach(); }

void step(const dial::Input &in) {
  const bool asleep = controls.blanked();
  const auto before = controls.game().stage();
  const auto change = controls.sample(in.ms, in.down, in.x, in.y, in.clicks);
  if (change == bookie::Refresh::None) return;
  const bool locking = before == bookie::Stage::Edit &&
                       controls.game().stage() == bookie::Stage::Locked;
  // Never expose private odds beside the public heading during a redraw.
  if (locking || controls.blanked()) dial::dark();
  if (controls.blanked()) return;
  view.invalidate(change);
  if (locking || asleep) dial::showFrame();
}
}
