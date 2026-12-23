#pragma once
#include <initializer_list>
struct State {
  unsigned flags, wait, delay, repeat, bounce;
  bool operator==(const State &b) const {
    return flags == b.flags && wait == b.wait && delay == b.delay &&
           repeat == b.repeat && bounce == b.bounce;
  }
};
inline bool plan(State a, State &out) {
  if (!(a.flags & 1) || !a.wait || a.bounce || a.wait > 20000 ||
      a.delay > 20000 || a.repeat > 20000)
    return false;
  out = a;
  out.wait = 0;
  return true;
}
struct Lease {
  State before{}, applied{};
  bool live = false;
  void start(State a, State b) {
    before = a;
    applied = b;
    live = true;
  }
  bool canUndo(State now) const { return live && now == applied; }
  void observe(State now) {
    if (!canUndo(now))
      live = false;
  }
};

enum class Priority { normal, above, other };
enum class Step { keep, raise, restore, stop };
inline Step gameStep(bool live, bool focused, Priority observed) {
  if (observed != (live ? Priority::above : Priority::normal))
    return Step::stop;
  if (live == focused)
    return Step::keep;
  return focused ? Step::raise : Step::restore;
}
inline unsigned switchGap(unsigned now, unsigned previous) {
  return now - previous;
}
