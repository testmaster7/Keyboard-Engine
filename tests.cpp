#include "policy.h"
#include <cassert>
#include <cstdio>
int main() {
  assert(gameStep(false, true, Priority::normal) == Step::raise);
  assert(gameStep(true, false, Priority::above) == Step::restore);
  assert(gameStep(true, true, Priority::above) == Step::keep);
  assert(gameStep(false, false, Priority::normal) == Step::keep);
  assert(gameStep(true, true, Priority::normal) == Step::stop);
  assert(gameStep(false, true, Priority::above) == Step::stop);
  for (bool live : {true, false})
    for (bool fg : {true, false})
      assert(gameStep(live, fg, Priority::other) == Step::stop);
  assert(switchGap(15, 0xfffffffau) == 21);
  for (unsigned f = 0; f < 256; ++f)
    for (unsigned delay : {0u, 1u, 20000u, 20001u})
      for (unsigned bounce : {0u, 30u}) {
        State a{f, delay, 250, 18, bounce};
        State b = a;
        bool ok = plan(a, b);
        assert(ok == bool((f & 1) && delay && delay <= 20000 && !bounce));
        if (ok) {
          assert(b.wait == 0);
          b.wait = delay;
          assert(a == b);
        } else
          assert(a == b);
      }
  State a{3, 120, 300, 20, 0}, b = a;
  assert(plan(a, b));
  Lease l;
  assert(!l.canUndo(b));
  l.start(a, b);
  assert(l.canUndo(b));
  assert(!l.canUndo(a));
  for (int i = 0; i < 5; i++) {
    State changed = b;
    unsigned State::*fields[] = {&State::flags, &State::wait, &State::delay,
                                 &State::repeat, &State::bounce};
    changed.*fields[i] += 1;
    Lease m = l;
    m.observe(changed);
    assert(!m.canUndo(changed));
    assert(!m.canUndo(b));
  }
  assert(!plan(State{3, 10, 30000, 10, 0}, b));
  puts("PASS - 2048 combinations, invalid values, external changes and restore "
       "guards");
}
