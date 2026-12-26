#include "phase_watch.h"
#include <cstdio>
using namespace motor;
static int bad = 0, done = 0;
#define CHECK(x) (++done, (x) ? 0 : (++bad, printf("FAILED line %d: %s\n", __LINE__, #x)))

struct Rig {
  PhaseWatch w; uint32_t a[3] = {8000, 8000, 8000}; bool known = true, remote = true, power = true; uint64_t t = 0;
  void run(uint64_t ms) { for (uint64_t end = t + ms; t < end; t += 10) w.step(known, a, remote, power, t); }
  void set(uint32_t x, uint32_t y, uint32_t z) { a[0] = x; a[1] = y; a[2] = z; }
};

int main() {
  { Rig r; r.run(60000); CHECK(!r.w.lost()); }
  // Each phase in turn, in time and not too early
  for (int k = 0; k < 3; k++) { Rig r; r.run(1000); r.a[k] = 0; r.run(2900); CHECK(!r.w.lost()); r.run(200); CHECK(r.w.lost());
    r.set(0, 0, 0); r.run(1000000); CHECK(r.w.lost());                       // stopped: stays lost
    r.remote = r.power = false; r.run(5000); CHECK(r.w.lost());              // a power cut looks like the selector
    r.power = true; r.run(900); CHECK(r.w.lost()); r.run(200); CHECK(!r.w.lost()); }
  // Still uneven on Local: it goes on telling
  { Rig r; r.remote = false; r.a[1] = 100; r.run(60000); CHECK(r.w.lost()); r.set(8000, 8000, 8000); r.run(1100); CHECK(!r.w.lost()); }
  // Just above and below the limit
  { Rig r; r.a[2] = 4900; r.run(60000); CHECK(!r.w.lost()); r.a[2] = 4700; r.run(3100); CHECK(r.w.lost()); }
  // Short dips don't add up
  { Rig r; for (int i = 0; i < 20; i++) { r.a[0] = 0; r.run(2000); r.a[0] = 8000; r.run(100); } CHECK(!r.w.lost()); }
  // Hardly any current, or a clamp that isn't known: no judgement
  { Rig r; r.set(1000, 0, 0); r.run(60000); CHECK(!r.w.lost()); r.set(9000, 0, 0); r.known = false; r.run(60000); CHECK(!r.w.lost()); }

  { SlowToOpen c(150); CHECK(!c.step(false, 0)); CHECK(c.step(true, 10)); CHECK(c.step(false, 20)); CHECK(c.step(false, 160)); CHECK(!c.step(false, 180));
    CHECK(c.step(true, 200)); CHECK(c.step(false, 300)); CHECK(c.step(true, 400)); CHECK(c.step(false, 500)); CHECK(c.step(false, 640)); CHECK(!c.step(false, 660)); }
  // The contactor's contact: an opening counts even if it closes again, and is reported at once
  { ContactorContact c(150); CHECK(!c.step(false, 0)); CHECK(!c.opening()); CHECK(c.step(true, 10)); CHECK(c.step(false, 20)); CHECK(c.opening()); CHECK(c.step(true, 40)); CHECK(c.opening());
    CHECK(!c.step(true, 180)); CHECK(!c.opening()); CHECK(c.step(true, 190)); CHECK(c.step(true, 1000)); CHECK(!c.opening()); }
  printf("%d checks of the phase watch, %d failed\n", done, bad);
  return bad != 0;
}
