#include "../firmware/Ventilation.h"
#include <cassert>
#include <cstdio>
#include <cstring>

Reading clean() {
  Reading r;
  r.rh = 50;
  r.voc = 100;
  r.nox = 1;
  r.climate = r.indices = r.analogReady = true;
  return r;
}

Controller start(Reading high, uint32_t when = 0) {
  Controller c;
  c.tick(when, high);
  c.tick(when + 1000, high);
  assert(!c.fan);
  c.tick(when + 2000, high);
  assert(c.fan);
  return c;
}

int main() {
  const Reading normal = clean();
  Reading humid = normal;
  humid.rh = 82;
  Controller spike;
  spike.tick(0, humid);
  spike.tick(1000, normal);
  spike.tick(2000, humid);
  assert(!spike.fan);
  Controller c = start(humid);
  for (unsigned t = 3000; t < 12000; t += 1000) {
    c.tick(t, normal);
    assert(c.fan);
  }
  c.tick(12000, normal);
  assert(!c.fan && !std::strcmp(c.state, "NORMAL"));

  Reading x = normal;
  x.voc = 170;
  for (unsigned i = 0; i < 4; ++i) c.tick(13000 + i * 1000, x);
  assert(!c.fan && !std::strcmp(c.state, "ELEVATED"));
  x.rh = 71;
  start(x);
  x = normal; x.voc = 250; start(x);
  x = normal; x.nox = 125; start(x);
  x = normal; x.mq = 70; start(x);
  x = normal; x.tgs = 70; start(x);
  x.analogReady = false;
  for (unsigned i = 0; i < 5; ++i) c.tick(20000 + i * 1000, x);
  assert(!c.fan && !std::strcmp(c.state, "BASELINE_NEEDED"));

  Controller fail = start(humid);
  x = normal; x.fault = true;
  for (unsigned i = 0; i < 4; ++i) fail.tick(20000 + i * 1000, x);
  assert(fail.fan && !std::strcmp(fail.state, "FAULT"));
  fail.tick(24000, normal);
  fail.tick(25000, normal);
  assert(fail.fan);
  fail.tick(26000, normal);
  assert(!fail.fan);

  Controller limit = start(humid);
  limit.tick(2000 + cfg::MAX_RUN_MS, humid);
  assert(!limit.fan && limit.locked);
  limit.test(3000 + cfg::MAX_RUN_MS);
  assert(!limit.fan);
  Controller wrap = start(humid, UINT32_MAX - 5000);
  wrap.tick(3000, normal); wrap.tick(4000, normal); wrap.tick(5000, normal);
  assert(wrap.fan);
  wrap.tick(8000, normal);
  assert(!wrap.fan);

  Controller manual;
  manual.test(250);
  manual.tick(5249, normal);
  assert(manual.fan);
  manual.tick(5250, normal);
  assert(!manual.fan && !manual.testing);
  Filter f;
  assert(f.add(300) == 300 && f.add(600) == 450 && f.add(900) == 600);
  assert(f.add(1200) == 900 && f.add(0) == 0 && f.add(600) == 600);
  assert(rise(800, 500) == 60 && rise(200, 300) == 0 && rise(700, 0) == 0);
  assert(!plausible(0) && !plausible(3100) && plausible(1250));
  std::puts("Ventilation controller tests passed.");
}
