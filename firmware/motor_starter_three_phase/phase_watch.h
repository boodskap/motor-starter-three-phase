// Watches the three currents of a three-phase motor. It uses no Arduino code, so it can be tested on a computer.
//
// The phase relay in the panel sees a phase that is missing or in the wrong order before the contactor.
// It can't see what goes wrong behind it: a burnt contact in the contactor, a loose wire, a broken cable.
// The motor then runs on two wires and burns out. The currents show it at once.
#pragma once
#include <stdint.h>

namespace motor {

struct PhaseSettings {
  uint32_t lowPercent = 60;   // a phase is lost when it carries less than this share of the highest one
  uint32_t lostMs = 3000;     // for this long
  uint32_t flowMa = 1000;     // below this the motor counts as off, and nothing is compared
};

class PhaseWatch {
 public:
  PhaseSettings settings;

  // A phase is missing now, or was missing on Remote and nobody has been at the motor since
  bool lost() const { return lost_; }

  // known: all three clamps work. power: the 24 V are there, so that `remote` can be believed.
  void step(bool known, const uint32_t (&ma)[3], bool remote, bool power, uint64_t now) {
    uint32_t low = ma[0], high = ma[0];
    for (uint32_t a : ma) {
      if (a < low) low = a;
      if (a > high) high = a;
    }
    const bool uneven = known && high > settings.flowMa && uint64_t(low) * 100 < uint64_t(high) * settings.lowPercent;
    if (!uneven) {
      unevenFrom_ = 0;
    } else if (!unevenFrom_) {
      unevenFrom_ = now ? now : 1;
    } else if (now - unevenFrom_ >= settings.lostMs) {
      lost_ = true;
    }
    // Only the selector at the motor releases it, turned away from Remote for a second
    if (!lost_ || uneven || remote || !power) {
      awayFrom_ = 0;
    } else if (!awayFrom_) {
      awayFrom_ = now ? now : 1;
    } else if (now - awayFrom_ >= 1000) {
      lost_ = false;
    }
  }

 private:
  bool lost_ = false;
  uint64_t unevenFrom_ = 0, awayFrom_ = 0;
};

// A contact that is believed at once when it closes, and when it opens only after a while. When the
// supply fails, several relays let go within some milliseconds, in any order. This way the reason is
// known before its consequences, and a power dip isn't taken for the red button or a trip.
class SlowToOpen {
 public:
  explicit SlowToOpen(uint32_t ms) : ms_(ms) {}
  bool step(bool closed, uint64_t now) {
    if (closed) {
      closed_ = true;
      openFrom_ = 0;
    } else if (closed_) {
      if (!openFrom_) openFrom_ = now ? now : 1;
      if (now - openFrom_ >= ms_) closed_ = false;
    }
    return closed_;
  }

 private:
  uint32_t ms_;
  bool closed_ = false;
  uint64_t openFrom_ = 0;
};

// The contactor's own contact. Once it has opened, the motor has stopped, even if the contact closes
// again at once: with a stuck start relay, the motor comes back when the red button is let go. So the
// opening always counts, after the same while, and the permit is taken away without waiting for it.
class ContactorContact {
 public:
  explicit ContactorContact(uint32_t ms) : ms_(ms) {}
  bool step(bool closed, uint64_t now) {
    if (!closed_) {
      closed_ = closed;
    } else if (openFrom_ || !closed) {
      if (!openFrom_) openFrom_ = now ? now : 1;
      if (now - openFrom_ >= ms_) {
        closed_ = false;
        openFrom_ = 0;
      }
    }
    return closed_;
  }
  // It has opened, and the reason isn't known yet
  bool opening() const { return openFrom_ != 0; }

 private:
  uint32_t ms_;
  bool closed_ = false;
  uint64_t openFrom_ = 0;
};

}  // namespace motor
