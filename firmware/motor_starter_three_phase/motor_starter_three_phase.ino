// Starts and stops a three-phase motor through a direct (DOL) starter, by order of the home receiver.
// Board: Seeed XIAO nRF52840 with a Wio-SX1262 radio, on the motor control unit's circuit board,
// with the clamp board on its extension pins.
//
// Two bought relays in the starter panel do the switching:
//   PERMIT  has to be on for the motor to run on Remote. It holds only while this program runs and
//           allows the motor to run.
//   START   is on for a moment to switch the motor on.
// Wire them only as in docs/wiring_diagram.pdf. START has a path of its own, and must never go
// straight across the green button: a stuck relay could then start the motor on Local.
//
// The rules are in motor_logic.h and phase_watch.h, the connections in panel.h and
// clamp_board.h. Radio, settings and set-up over USB are the same in all products: sensor_node.h and
// order_node.h.
#include "order_node.h"

#include "clamp_board.h"
#include "motor_logic.h"
#include "panel.h"
#include "phase_watch.h"

// Used by both the motor task and the radio code, always inside a critical section
motor::Control control;
motor::Inputs inputs;
panel::Contacts contacts;
bool contactsLost = true;   // no good answer from the port expander
motor::PhaseWatch phases;
bool clampKnown[3] = {}, clampWrong = false;
uint32_t milliamps[3] = {};
uint64_t motorNow = 0;      // milliseconds since the start, never wraps
volatile uint32_t beats = 0;  // counts up while the motor task runs

struct Lock {
  Lock() { taskENTER_CRITICAL(); }
  ~Lock() { taskEXIT_CRITICAL(); }
};

// The converter's 5 V, or a USB cable
bool mainsOn() { return NRF_POWER->USBREGSTATUS & POWER_USBREGSTATUS_VBUSDETECT_Msk; }

// The radio part of the program tells that it still runs. Without it no order to stop would be heard.
volatile uint32_t loopAt = 0;
constexpr int32_t MOST_SILENT_S = 60;
void radioPartRuns() { loopAt = xTaskGetTickCount(); }

// sensor_node.h asks: a weak battery must not make the unit report seldom or stop listening while the 24 V is there
bool supplied() { return mainsOn(); }

// ---------- The motor task ----------

void motorTask(void*) {
  static panel::Expander expander;
  static panel::Clamp clamp;
  static panel::ClampBoard others;
  motor::ContactorContact contact(OPEN_MS);
  motor::SlowToOpen healthy(OPEN_MS);
  int firstWrong = 0;  // how long clamp 1 has been wrong at normal currents, in steps of 10 ms
  panel::Contacts seen, before;
  uint32_t lastTick = xTaskGetTickCount(), goodAt = lastTick;
  uint64_t ticks = 0;
  bool level = false, lost = true;
  for (uint32_t turn = 0;; turn++) {
    vTaskDelay(1);  // one tick is just under a millisecond
    const uint32_t tick = xTaskGetTickCount();
    ticks += static_cast<uint32_t>(tick - lastTick);
    lastTick = tick;
    const uint64_t now = ticks * 1000 / configTICK_RATE_HZ;

    // The permit relay holds only while this pin keeps changing. If the program hangs, it lets go.
    level = control.permit() && !contact.opening() && !level;
    digitalWrite(panel::PIN_PERMIT, level ? HIGH : LOW);
    clamp.sample();
    others.sample();

    if (turn % 10) continue;
    panel::Contacts fresh;
    if (expander.exchange(control.startPulse(now), control.permit(), fresh) && fresh.known) {
      goodAt = tick;
      // A contact bounces, so two readings in a row have to agree
      if (fresh.remote == before.remote) seen.remote = fresh.remote;
      if (fresh.runs == before.runs) seen.runs = fresh.runs;
      if (fresh.healthy == before.healthy) seen.healthy = fresh.healthy;
      if (fresh.supply == before.supply) seen.supply = fresh.supply;
      before = fresh;
      lost = false;
    } else if (tick - goodAt > configTICK_RATE_HZ / 4) {
      // Without its inputs the unit knows nothing, so nothing is allowed
      seen = before = panel::Contacts();
      lost = true;
    }

    Lock lock;
    motorNow = now;
    contacts = seen;
    contactsLost = lost;
    inputs.remote = seen.remote;
    inputs.power = !lost && mainsOn();
    clampKnown[0] = clamp.plausible();
    clampWrong = clamp.ready() && !clamp.plausible();
    milliamps[0] = clamp.milliamps();
    for (int i = 0; i < 2; i++) {
      clampKnown[i + 1] = others.plausible(i);
      clampWrong |= others.ready(i) && !others.plausible(i);
      milliamps[i + 1] = others.milliamps(i);
    }
    // A motor that can't turn, because a phase is missing, takes several times its normal current. The
    // clamps then push up the middle that they share. They still show which phase has no current.
    uint32_t most = 0;
    for (uint32_t a : milliamps)
      if (a > most) most = a;
    if (most > CLAMP_AMPS_PER_VOLT * 1000 && others.there()) {
      clampKnown[0] = clamp.ready() && firstWrong < 100;
      for (int i = 0; i < 2; i++) clampKnown[i + 1] = others.attached(i);
      clampWrong = !(clampKnown[0] && clampKnown[1] && clampKnown[2]);
    } else {
      firstWrong = !clampWrong || clampKnown[0] ? 0 : firstWrong + (firstWrong < 100);
    }
    // The highest one decides whether the motor has power, and whether a pump runs dry
    inputs.currentKnown = false;
    inputs.currentMa = 0;
    for (int i = 0; i < 3; i++) {
      if (!clampKnown[i]) continue;
      inputs.currentKnown = true;
      if (milliamps[i] > inputs.currentMa) inputs.currentMa = milliamps[i];
    }
    // With a loose 24 V wire every contact reads open. Then the selector says nothing, and releases nothing
    const bool selectorKnown = inputs.power && seen.supply && seen.healthy;
    phases.step(clampKnown[0] && clampKnown[1] && clampKnown[2], milliamps, inputs.remote, selectorKnown, now);
    inputs.supplyOk = seen.supply && !phases.lost();
    inputs.contact = contact.step(seen.runs, now) && !lost;
    // The phase relay sits in front of the overload relay in the control circuit. While it is open,
    // the overload's relay K3 has no voltage and says nothing.
    inputs.tripped = !healthy.step(seen.healthy || !seen.supply, now);
    // The other task may have told after `tick` was read, so the difference can be below 0
    if (static_cast<int32_t>(tick - loopAt) > static_cast<int32_t>(MOST_SILENT_S * configTICK_RATE_HZ)) control.deaf(now);
    control.step(inputs, now);
    beats++;
  }
}

// ---------- What the shared code asks for ----------

void takeMotorSettings() {
  motor::Settings s;
  s.restS = setting(sensorlink::kRestS);
  s.mostStarts = setting(sensorlink::kMostStarts);
  s.linkLossMin = setting(sensorlink::kLinkLossMin);
  s.proofS = setting(sensorlink::kProofS);
  s.longestRunMin = setting(sensorlink::kMaxRunMin);
  s.normalMa = setting(sensorlink::kNormalMa);
  s.dryPercent = setting(sensorlink::kDryPercent);
  s.flowMa = uint32_t(CLAMP_AMPS_PER_VOLT * 1000 / 30);
  s.resetThere = RESET_AT_MOTOR;
  motor::PhaseSettings p;
  p.lowPercent = PHASE_LOW_PERCENT;
  p.lostMs = PHASE_LOST_MS;
  p.flowMa = s.flowMa;
  Lock lock;
  control.settings = s;
  phases.settings = p;
}

sensorlink::Why whyFor(motor::Reason r) {
  switch (r) {
    case motor::Reason::kNone: return sensorlink::kNoReason;
    case motor::Reason::kNotRemote: return sensorlink::kNotOnRemote;
    case motor::Reason::kTripped: return sensorlink::kIsTripped;
    case motor::Reason::kSupply: return sensorlink::kNoSupply;
    case motor::Reason::kResting: return sensorlink::kResting;
    case motor::Reason::kTooManyStarts: return sensorlink::kTooManyStarts;
    case motor::Reason::kStillRunning: return sensorlink::kStillStopping;
    case motor::Reason::kResetThere: return sensorlink::kStoppedHere;
    default: return sensorlink::kUnitFault;
  }
}

uint8_t lastWhy = sensorlink::kNoReason;

void obeyOrder(const sensorlink::UnitOrder& order, sensorlink::UnitReply& reply) {
  const bool start = order.action == sensorlink::kStart;
  Lock lock;
  if (start && contactsLost) {
    reply.why = lastWhy = sensorlink::kUnitFault;
    return;  // kOrderRefused is filled in already
  }
  if (start && control.permit()) {
    reply.why = sensorlink::kAlreadyRunning;
    return;
  }
  if (!control.order(start, inputs, motorNow)) {
    reply.why = lastWhy = whyFor(control.refused());
    reply.waitS = control.restLeftS(motorNow);
    return;
  }
  if (start) lastWhy = sensorlink::kNoReason;
  reply.result = sensorlink::kOrderTaken;
  reply.why = sensorlink::kNoReason;
}

uint8_t unitState() {
  Lock lock;
  return (control.running() ? sensorlink::kStateRunning : 0) | (inputs.remote ? sensorlink::kStateRemote : 0) |
         (!contactsLost && inputs.remote && inputs.tripped ? sensorlink::kStateTripped : 0);
}

// What the receiver should hear about at once
uint32_t picture() {
  Lock lock;
  return control.running() | inputs.remote << 1 | inputs.tripped << 2 | inputs.supplyOk << 3 |
         control.notObeyed() << 4 | control.dry() << 5 | contactsLost << 6 |
         control.waitsForReset() << 7 | clampWrong << 8;
}
uint32_t told = 0;
bool toldMains = false;

// The motor task has to count up. If it stands still, the permit has dropped already: start again.
void lookAfterMotorTask() {
  static uint32_t lastBeats = 0, changedAt = millis();
  if (beats != lastBeats) {
    lastBeats = beats;
    changedAt = millis();
  } else if (millis() - changedAt > 3000) {
    NVIC_SystemReset();
  }
}

void measure(sensorlink::Report& report, float) {
  radioPartRuns();
  takeMotorSettings();
  told = picture();
  toldMains = mainsOn();
  Lock lock;
  auto& v = report.values;
  const bool known = !contactsLost;
  if (known) {
    // Without its 24 V the unit sees every contact as open, and with the contacts' own 24 V wire off too. On
    // Local the motor may run all the same, so then nothing is said about it. V may be a bridge at the
    // unit's own terminals, so a closed V proves nothing.
    const bool sees = contacts.remote || contacts.runs || contacts.healthy;
    if ((toldMains && sees) || control.running()) v.add(sensorlink::kRunning, control.running());
    if (toldMains) v.add(sensorlink::kRemoteAllowed, inputs.remote);
    // Without its 24 V the contacts say nothing about the motor's protection
    v.add(sensorlink::kTripped, toldMains && inputs.tripped);
    v.add(sensorlink::kSupplyFault, toldMains && !inputs.supplyOk);
  }
  v.add(sensorlink::kNotObeyed, control.notObeyed());
  v.add(sensorlink::kRunningDry, control.dry());
  v.add(sensorlink::kSensorFault, !known || clampWrong);
  v.add(sensorlink::kMainsOn, toldMains);
  // A report holds twelve readings, so the run time and the number of starts are left out here
  static const uint8_t kPhase[] = {sensorlink::kPhase1, sensorlink::kPhase2, sensorlink::kPhase3};
  for (int i = 0; i < 3; i++)
    if (clampKnown[i]) v.add(kPhase[i], (milliamps[i] + 50) / 100);
  v.add(sensorlink::kRefusedWhy, control.waitsForReset() ? uint8_t(sensorlink::kStoppedHere) : lastWhy);
}

bool reportNow() {
  radioPartRuns();
  lookAfterMotorTask();
  return picture() != told || mainsOn() != toldMains;
}

void reported(bool delivered) {
  // New settings came with the answer
  takeMotorSettings();
  if (!delivered) return;
  Lock lock;
  control.heard(motorNow);
}

void prepareSensor() {
  // First of all: no permit
  pinMode(panel::PIN_PERMIT, OUTPUT);
  digitalWrite(panel::PIN_PERMIT, LOW);
  pinMode(panel::PIN_EXPANDER, OUTPUT);
  digitalWrite(panel::PIN_EXPANDER, HIGH);
}

void setup() {
  beginNode();
  takeMotorSettings();
  control.begin(0);
  radioPartRuns();
  xTaskCreate(motorTask, "motor", 512, nullptr, TASK_PRIO_HIGH, nullptr);
}

void loop() { runNode(); }
