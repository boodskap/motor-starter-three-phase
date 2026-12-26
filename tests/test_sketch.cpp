// Runs the real sketch against a pretend starter panel.
#include "motor_starter_three_phase.ino"

#include <algorithm>
#include <cstdio>
#include <functional>
#include <vector>

uint32_t fakeTicks = 5000;
uint8_t fakeLevel[8] = {};
FakePower fakePower = {1};
FakeAdc fakeAdc;
FakeExpander expanderChip;
FakeConverter converterChip;
FakeSpi SPI;
std::map<uint8_t, int32_t> fakeSettings;

static int bad = 0, done = 0;
#define CHECK(x) (++done, (x) ? 0 : (++bad, printf("FAILED line %d: %s\n", __LINE__, #x)))

// ---------- The panel: a starter with a contact that holds itself, and the pump behind it ----------
struct Panel {
  bool remote = true, healthy = true, supply = true, welded = false, redButton = false, on = false;
  bool radioBusy = false, wireOff = false, clampOff = false, wireLoose = false, receiver = true;
  double amps = 8;
  double part[3] = {1, 1, 1};  // of these amperes, in each phase
  int brokenWire = 0;          // 2 or 3: that clamp is off
  int k3Late = 0;              // milliseconds that the overload's relay needs longer than the phase relay's
  int k3Since = 0;
  bool auxStuckOpen = false;
  bool startStuck = false;     // the start relay K2
  double diode = 0.6;          // of the protection chips. They push the clamps' middle up at high currents
  int supplyLag = 0;           // K4 lets go this much later than K3 and the contactor
  double charge = 0;  // of the capacitor behind the permit pin, 0 to 1
  uint8_t lastPermit = 0;
  int starts = 0;
  bool wasStart = false;
} p;

double clampVolts(int phase) {
  return p.on ? p.amps * p.part[phase] / 30 * 1.41421356 * sin(2 * M_PI * (50 * fakeTicks / 1024.0 + phase / 3.0)) : 0;
}
double push() {
  double most = 0;
  for (double x : p.part) most = std::max(most, x);
  const double up = p.on ? p.amps * most / 30 * 1.41421356 - p.diode - 1.58 : 0;
  return up > 0 ? up : 0;
}
int16_t fakeClamp() {
  if (p.wireLoose)  // picks up mains, until the chip's own resistor pulls it down
    return fakeAdc.CH[0].CONFIG & 1 ? 5 : int16_t((1.65 + 0.6 * sin(2 * M_PI * 50 * fakeTicks / 1024.0)) * 4096 / 3.6);
  const double v = (1.6 + push() + clampVolts(0)) * 4096 / 3.6;
  return p.clampOff ? 0 : int16_t(v < 0 ? 0 : v > 4095 ? 4095 : v);
}
int16_t fakeOtherClamp(int which) {
  if (p.brokenWire == which + 2) return 3;
  const double v = (1.58 + push() + clampVolts(which + 1)) * 4096 / 3.3;
  return int16_t(v < 0 ? 0 : v > 4095 ? 4095 : v);
}
void digitalWrite(uint8_t pin, uint8_t level) {
  if (pin == D6 && level == LOW) expanderChip.select();
  if (pin == D7 && level != p.lastPermit) {  // only a change brings charge
    p.lastPermit = level;
    if (level) p.charge += (1 - p.charge) * 0.2;
  }
  fakeLevel[pin] = level;
}
// What happens when, in milliseconds from the start
struct Finished {};
struct Step { uint32_t ms; std::function<void()> what; };
std::vector<Step> plan;
size_t nextStep = 0;
uint32_t begunAt = 0;
bool radioPartStuck = false;
void vTaskDelay(uint32_t ticks) {
  if (!radioPartStuck) radioPartRuns();
  for (uint32_t i = 0; i < ticks; i++) {
    fakeTicks++;
    p.charge *= 1 - 1 / 480.0;
    const bool permit = p.charge > 0.4;
    const bool start = expanderChip.reg[0x14 + 1] & 16 || p.startStuck;
    if (start && !p.wasStart) p.starts++;
    p.wasStart = start;
    if (p.remote) {
      if (start && permit && p.healthy && p.supply && !p.redButton) p.on = true;
      if ((!permit || !p.healthy || !p.supply || p.redButton) && !p.welded) p.on = false;
    }
    // K3 is fed behind the phase relay, and may be faster or slower than K4
    p.k3Since = p.supply ? p.k3Since + 1 : 0;
    const bool k3 = p.healthy && p.k3Since > p.k3Late, k4 = p.supply || (p.supplyLag > 0 && p.supplyLag--);
    fakeLevel[D4] = p.radioBusy && fakeTicks % 7 ? LOW : HIGH;
    expanderChip.reg[0x13] = uint8_t(~((p.remote ? 1 : 0) | (p.on && !p.auxStuckOpen ? 2 : 0) | (k3 ? 4 : 0) | (k4 ? 8 : 0)));
    // The 24 V wire to the contacts is loose
    if (p.wireOff) expanderChip.reg[0x13] = 0xFF;
  }
  const uint32_t ms = uint64_t(fakeTicks - begunAt) * 1000 / 1024;
  if (p.receiver && ms % 60000 == 0) reported(true);
  while (nextStep < plan.size() && ms >= plan[nextStep].ms) plan[nextStep++].what();
  if (nextStep == plan.size()) throw Finished();
}

sensorlink::UnitReply ask(uint8_t action) {
  sensorlink::UnitOrder o;
  o.action = action;
  sensorlink::UnitReply r;
  r.result = sensorlink::kOrderRefused;
  r.why = sensorlink::kCannotDoThat;
  obeyOrder(o, r);
  return r;
}
int32_t value(uint8_t code, int32_t none = -999) {
  sensorlink::Report r;
  measure(r, 25);
  return r.values.get(code, none);
}

void play(std::vector<Step> steps) {
  plan = steps;
  nextStep = 0;
  begunAt = fakeTicks;
  control = motor::Control();
  phases = motor::PhaseWatch();
  inputs = motor::Inputs();
  contactsLost = true;
  motorNow = 0;
  lastWhy = 0;
  expanderChip = FakeExpander();
  setup();
  try { motorTask(nullptr); } catch (Finished&) {}
}

int main() {
  using namespace sensorlink;
  fakeSettings[kNormalMa] = 8000;

  // A normal run, and what the receiver hears
  play({{0, [] { CHECK(ask(kStart).why == kUnitFault); }},
        {500, [] { CHECK(ask(kStart).why == kResting); CHECK(ask(kStart).waitS >= 59); CHECK(value(kRunning) == 0); CHECK(value(kRemoteAllowed) == 1);
                   CHECK(value(kTripped) == 0); CHECK(value(kSupplyFault) == 0); CHECK(value(kSensorFault) == 0); CHECK(p.starts == 0); }},
        {61000, [] { CHECK(ask(kStart).result == kOrderTaken); CHECK(ask(kStart).why == kAlreadyRunning); }},
        {63000, [] { CHECK(p.on); CHECK(p.starts == 1); CHECK(reportNow()); CHECK(value(kRunning) == 1); CHECK(!reportNow()); CHECK(value(kRefusedWhy) == 0);
                     CHECK(abs(value(kPhase1) - 80) < 3); CHECK(abs(value(kPhase2) - 80) < 3); CHECK(abs(value(kPhase3) - 80) < 3);
                     CHECK(value(kCurrent) == -999); CHECK(unitState() == (kStateRunning | kStateRemote)); }},
        {200000, [] { CHECK(ask(kStop).result == kOrderTaken); }},
        {201000, [] { CHECK(!p.on); CHECK(value(kRunning) == 0); CHECK(value(kNotObeyed) == 0); CHECK(control.starts24h(motorNow) == 1); }}});

  // The radio keeps the bus busy most of the time: nothing changes for the motor
  p.radioBusy = true;
  play({{61000, [] { ask(kStart); }}, {63000, [] { CHECK(p.on); }}, {120000, [] { CHECK(p.on); ask(kStop); }}, {121000, [] { CHECK(!p.on); }}});
  p.radioBusy = false;

  // Things that stop it. It stays off when they are gone
  for (int k = 0; k < 6; k++)
    play({{61000, [] { ask(kStart); }},
          {63000, [k] { CHECK(p.on);
      if (k == 0) p.healthy = false;
      if (k == 1) p.supply = false;
      if (k == 2) p.redButton = true;
                        if (k == 3) expanderChip.broken = true;
      if (k == 4) p.amps = 3;
      if (k == 5) p.receiver = false; }},
          {k < 4 ? 64500u : k == 4 ? 90000u : 990000u, [k] { CHECK(!p.on); CHECK(!control.permit()); CHECK(p.charge < 0.4); CHECK(value(kSensorFault) == (k == 3)); CHECK(value(kRunningDry) == (k == 4));
                         CHECK(value(kTripped) == (k == 3 ? -999 : k == 0)); p = Panel(); expanderChip.broken = false; }},
          {1100000, [] { CHECK(!p.on); CHECK(!control.permit()); }}});

  // After the red button the page has to wait for somebody at the motor
  play({{61000, [] { ask(kStart); }}, {63000, [] { p.redButton = true; }}, {64000, [] { p.redButton = false; }},
        {130000, [] { CHECK(!p.on); CHECK(ask(kStart).why == kStoppedHere); CHECK(value(kRefusedWhy) == kStoppedHere); p.remote = false; }},
        {132000, [] { p.remote = true; }}, {133000, [] { CHECK(ask(kStart).result == kOrderTaken); }}, {134000, [] { CHECK(p.on); p = Panel(); }}, {134100, [] {}}});

  // The 24 V wire to the contacts is loose for a while. That is not somebody who turned the selector
    play({{61000, [] { ask(kStart); }}, {63000, [] { CHECK(p.on); p.redButton = true; }}, {64000, [] { p.redButton = false; }}, {130000, [] { CHECK(ask(kStart).why == kStoppedHere); p.wireOff = true; }},
          {140000, [] { CHECK(value(kNotObeyed) == 0); p.wireOff = false; }}, {142000, [] { CHECK(!p.on); CHECK(ask(kStart).why == kStoppedHere); p.remote = false; }}, {144000, [] { p.remote = true; }},
          {145000, [] { CHECK(ask(kStart).result == kOrderTaken); }}, {147000, [] { CHECK(p.on); p = Panel(); }}, {147100, [] {}}});
  // On Local, with nothing seen of the current: the loose wire must not turn a running motor into "off"
  play({{100, [] { p.remote = false; p.on = true; }}, {30000, [] { CHECK(value(kRunning) == 1); p.amps = 0.5; p.wireOff = true; }}, {40000, [] { CHECK(p.on); CHECK(value(kRunning) == -999); CHECK(value(kMainsOn) == 1); p.wireOff = false; }},
        {41000, [] { CHECK(value(kRunning) == 1); p = Panel(); }}, {41100, [] {}}});
  // The unit restarts while the contactor is in. It lets go with the permit relay: no false alarm
  p.on = true;
  p.charge = 1;
  play({{20000, [] { CHECK(!p.on); CHECK(value(kNotObeyed) == 0); CHECK(!control.waitsForReset()); }}, {61500, [] { CHECK(ask(kStart).result == kOrderTaken); }}, {63000, [] { CHECK(p.on); p = Panel(); }}, {63100, [] {}}});

  // Nor does it release what the clamps found
  play({{61000, [] { ask(kStart); }}, {70000, [] { p.part[1] = 0; }}, {76000, [] { CHECK(!p.on); CHECK(value(kSupplyFault) == 1); p.part[1] = 1; p.wireOff = true; }}, {80000, [] { p.wireOff = false; }},
        {150000, [] { CHECK(value(kSupplyFault) == 1); CHECK(ask(kStart).result != kOrderTaken); p.remote = false; }}, {152000, [] { p.remote = true; }}, {153000, [] { CHECK(value(kSupplyFault) == 0); p = Panel(); }}, {153100, [] {}}});

  // In Local the motor belongs to the people there
  play({{100, [] { p.remote = false; p.on = true; }}, {90000, [] { CHECK(value(kRunning) == 1); CHECK(value(kNotObeyed) == 0); CHECK(ask(kStart).why == kNotOnRemote); p = Panel(); }}, {90100, [] {}}});

  // Without its 24 V the unit can't see the contacts, so it doesn't say that the motor is off
  play({{100, [] { p.remote = false; }}, {5000, [] { CHECK(value(kRunning) == 0); fakePower.USBREGSTATUS = 0; }},
        {9000, [] { CHECK(value(kRunning) == -999); CHECK(value(kRemoteAllowed) == -999); CHECK(value(kMainsOn) == 0); fakePower.USBREGSTATUS = 1; p = Panel(); }}, {9100, [] {}}});

  // A stuck contactor
  play({{61000, [] { ask(kStart); }}, {63000, [] { p.welded = true; ask(kStop); }}, {70000, [] { CHECK(p.on); CHECK(value(kNotObeyed) == 1); CHECK(ask(kStart).why == kStillStopping); p = Panel(); }}, {70100, [] {}}});

  // A clamp that is not plugged in is a fault, and doesn't stop the motor
  p.clampOff = true;
  play({{61000, [] { ask(kStart); }}, {90000, [] { CHECK(p.on); CHECK(value(kSensorFault) == 1); CHECK(value(kPhase1) == -999); CHECK(abs(value(kPhase2) - 80) < 3); ask(kStop); p = Panel(); }}, {90600, [] {}}});

  // A phase lost behind the contactor: each phase, and the pattern of a phase lost before a delta-star transformer
  for (int k = 0; k < 4; k++)
    play({{61000, [] { ask(kStart); }},
          {70000, [k] { CHECK(p.on); CHECK(value(kSupplyFault) == 0);
                        for (int i = 0; i < 3; i++) p.part[i] = k == 3 ? (i == 1 ? 2 : 1) : i == k ? 0 : 1.7; }},
          {72000, [] { CHECK(p.on); }},
          {74500, [] { CHECK(!p.on); CHECK(value(kSupplyFault) == 1); CHECK(value(kTripped) == 0); CHECK(reportNow() == false); p.part[0] = p.part[1] = p.part[2] = 1; }},
          // Everything looks good again without current, but only somebody at the motor may release it
          {200000, [] { CHECK(ask(kStart).why == kNoSupply); CHECK(value(kSupplyFault) == 1); fakePower.USBREGSTATUS = 0; p.remote = false; }},
          {203000, [] { fakePower.USBREGSTATUS = 1; p.remote = true; }},
          {204000, [] { CHECK(ask(kStart).why == kNoSupply); p.remote = false; }},
          {206000, [] { p.remote = true; }},
          {207000, [] { CHECK(value(kSupplyFault) == 0); CHECK(ask(kStart).result == kOrderTaken); }},
          {209000, [] { CHECK(p.on); p = Panel(); }}, {209100, [] {}}});

  // A start on two phases
  play({{61000, [] { p.part[2] = 0; p.amps = 60; ask(kStart); }}, {62000, [] { CHECK(p.on); }}, {66000, [] { CHECK(!p.on); CHECK(value(kSupplyFault) == 1); p = Panel(); }}, {66100, [] {}}});

  // The same with a motor that can't turn, up to currents far above the clamps' range
  for (int amps : {25, 30, 35, 40, 45, 50, 55, 60, 67, 75, 85, 100})
    for (int k = 0; k < 3; k++)
      for (double diode : {0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9})
        play({{61000, [=] { p.part[k] = 0; p.amps = amps; p.diode = diode; ask(kStart); }}, {62000, [] { CHECK(p.on); }},
              {66000, [] { CHECK(!p.on); CHECK(value(kSupplyFault) == 1); CHECK(value(kSensorFault) == 0); p = Panel(); }}, {66100, [] {}}});
  // A healthy start with the same currents is no fault
  for (int amps : {30, 45, 60, 85})
    play({{61000, [=] { p.amps = amps; ask(kStart); }}, {61000 + 5500, [] { CHECK(p.on); CHECK(value(kSupplyFault) == 0); CHECK(value(kSensorFault) == 0); p.amps = 11; }},
          {75000, [] { CHECK(p.on); CHECK(value(kSensorFault) == 0); p = Panel(); }}, {75100, [] {}}});
  // Neither is one with a clamp that was broken before: that stays a fault of the clamp
  for (int k = 0; k < 3; k++)
    play({{100, [k] { if (k) p.brokenWire = k + 1; else p.clampOff = true; }}, {61000, [] { p.amps = 60; ask(kStart); }},
          {67000, [] { CHECK(p.on); CHECK(value(kSensorFault) == 1); CHECK(value(kSupplyFault) == 0); p = Panel(); }}, {67100, [] {}}});
  // Clamp 1 hangs loose and picks up a voltage: a fault, no current, and a motor that keeps running
  for (int amps : {8, 60})
    play({{100, [] { p.wireLoose = true; }}, {5000, [] { CHECK(!control.running()); CHECK(value(kSensorFault) == 1); CHECK(value(kPhase1) == -999); }},
          {61000, [=] { p.amps = amps; ask(kStart); }}, {67000, [] { CHECK(p.on); CHECK(value(kSensorFault) == 1); CHECK(value(kSupplyFault) == 0); p = Panel(); }}, {67100, [] {}}});
  // No clamp board, and a big motor starts
  converterChip.there = false;
  play({{61000, [] { p.amps = 60; ask(kStart); }}, {67000, [] { CHECK(p.on); CHECK(value(kSensorFault) == 1); p = Panel(); }}, {67100, [] {}}});
  converterChip.there = true;

  // The start relay is stuck, and somebody only taps the red button: the motor may come back for a moment, never for longer
  for (int tap : {30, 60, 100, 150, 300, 500, 1500})
    play({{61000, [] { ask(kStart); }}, {70000, [] { CHECK(p.on); p.startStuck = true; p.redButton = true; }}, {uint32_t(70000 + tap), [] { p.redButton = false; }},
          {71600, [] { CHECK(!p.on); CHECK(!control.permit()); }}, {140000, [] { CHECK(!p.on); CHECK(ask(kStart).why == kStoppedHere); p = Panel(); }}, {140100, [] {}}});

  fakeSettings[kNormalMa] = 0;
  // Currents that differ a little, and a motor of its own weight only, are no lost phase
  play({{61000, [] { ask(kStart); }}, {63000, [] { p.part[1] = 0.7; }}, {90000, [] { CHECK(p.on); p.amps = 0.9; p.part[1] = 0; }}, {120000, [] { CHECK(p.on); p = Panel(); }}, {120100, [] {}}});
  fakeSettings[kNormalMa] = 8000;

  // A broken clamp wire, and a clamp board that isn't there: a fault, and the motor keeps running
  for (int k = 0; k < 3; k++)
    play({{61000, [] { ask(kStart); }}, {70000, [k] { if (k == 2) converterChip.there = false; else p.brokenWire = k + 2; }},
          {90000, [k] { CHECK(p.on); CHECK(value(kSensorFault) == 1); CHECK(value(kSupplyFault) == 0); CHECK(abs(value(kPhase1) - 80) < 3);
                        CHECK((value(kPhase2) == -999) == (k != 1)); CHECK((value(kPhase3) == -999) == (k != 0));
                        ask(kStop); p = Panel(); converterChip.there = true; }}, {90600, [] {}}});

  // The phase relay opens. The other relays let go before or after it: never taken for a trip or the red button
  for (int k = 0; k < 4; k++)
    play({{61000, [] { ask(kStart); }}, {70000, [k] { p.supply = false; p.supplyLag = k * 30; }},
          {70400, [] { CHECK(!p.on); CHECK(!control.permit()); CHECK(value(kSupplyFault) == 1); CHECK(value(kTripped) == 0); p.k3Late = 80; p.supply = true; }},
          {140000, [] { CHECK(!p.on); CHECK(value(kSupplyFault) == 0); CHECK(value(kTripped) == 0); CHECK(!control.waitsForReset()); CHECK(ask(kStart).result == kOrderTaken); }},
          {142000, [] { CHECK(p.on); p = Panel(); }}, {142100, [] {}}});

  // Two stuck contacts of the contactor: the auxiliary contact says off, and clamps 2 and 3 see current
  play({{61000, [] { ask(kStart); }}, {63000, [] { p.auxStuckOpen = true; p.welded = true; p.part[0] = 0; ask(kStop); }},
        {75000, [] { CHECK(value(kRunning) == 1); CHECK(value(kNotObeyed) == 1); CHECK(value(kSupplyFault) == 1); CHECK(!control.permit()); p = Panel(); }}, {75100, [] {}}});

  // A report never holds more than twelve readings
  { sensorlink::Report r; for (int i = 0; i < 3; i++) clampKnown[i] = true; contactsLost = false; measure(r, 25); CHECK(r.values.count == 12); }

  // How long the motor is still held after the program stops changing the pin
  p.charge = 1;
  int held = 0;
  while (p.charge > 0.4) { p.charge *= 1 - 1 / 480.0; held++; }
  CHECK(held < 1000);

  // The radio part stands still while the motor runs: no stop order would be heard, so the motor stops
  play({{62000, [] { CHECK(ask(kStart).result == kOrderTaken); }}, {67000, [] { CHECK(control.permit()); radioPartStuck = true; }}, {112000, [] { CHECK(control.permit()); }},
        {129000, [] { CHECK(!control.permit()); radioPartStuck = false; p = Panel(); }}, {130000, [] {}}});

  // A weak battery matters only without the 24 V
  fakePower.USBREGSTATUS = 0;
  CHECK(!supplied());
  fakePower.USBREGSTATUS = 1;
  CHECK(supplied());

  printf("%d checks of the sketch, %d failed\n", done, bad);
  return bad != 0;
}
