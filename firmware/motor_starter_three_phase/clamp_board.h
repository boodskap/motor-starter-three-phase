// The second and the third current clamp, on the clamp board: a two-channel converter (MCP3202) on the
// radio's SPI pins. The port expander selects it, because no pin of the XIAO is free.
//
// Called from the motor task only, under the same rules as panel.h: never while the radio is selected.
// The converter is selected and released again within one call, so the radio never finds it on the bus.
#pragma once
#include "panel.h"

namespace panel {

class ClampBoard {
 public:
  // Call it every millisecond. It reads the two clamps in turn, so each one 500 times a second.
  void sample() {
    // Without a result for this long (the radio kept the bus), the old ones say nothing about now
    for (Sum& s : sums_)
      if (++s.age > 600) s = Sum();
    int16_t raw;
    if (!convert(next_, raw)) return;
    Sum& s = sums_[next_];
    next_ = !next_;
    s.sum += raw;
    s.squares += int64_t(raw) * raw;
    if (++s.n < 100) return;  // about ten turns of a 50 Hz supply
    const float mean = float(s.sum) / s.n;
    const float spread = float(s.squares) / s.n - mean * mean;
    const float volts = 3.3f / 4096;
    s.middle = mean * volts;
    s.amps = sqrtf(spread > 0 ? spread : 0) * volts * CLAMP_AMPS_PER_VOLT;
    s.sum = 0;
    s.squares = 0;
    s.n = 0;
    s.age = 0;
    s.ready = true;
  }
  // which: 0 for clamp 2, 1 for clamp 3
  bool ready(int which) const { return sums_[which].ready; }
  // The clamps rest at half of the supply. A broken wire is pulled to 0 V, a missing board reads 0 or 3.3 V
  bool plausible(int which) const { return ready(which) && sums_[which].middle > 1.3f && sums_[which].middle < 1.9f; }
  // Far above their range, the clamps push the middle that all three share upwards. That is no broken
  // wire: a broken one is pulled to 0 V.
  bool attached(int which) const { return ready(which) && sums_[which].middle > 1.3f; }
  // Without the board both inputs read 3.3 V
  bool there() const { return (attached(0) && sums_[0].middle < 3.2f) || (attached(1) && sums_[1].middle < 3.2f); }
  uint32_t milliamps(int which) const { return uint32_t(sums_[which].amps * 1000 + 0.5f); }

 private:
  struct Sum {
    int64_t sum = 0, squares = 0;
    int n = 0, age = 0;  // age in milliseconds, about 200 for each result
    float middle = 0, amps = 0;
    bool ready = false;
  };

  static bool convert(int channel, int16_t& raw) {
    uint8_t on[] = {0x40, 0x14, 0x00}, off[] = {0x40, 0x14, 0x01};  // the expander's pin GPA0
    if (!transfer(on, sizeof(on))) return false;
    // Start bit, one input against GND, which input, highest bit first
    uint8_t data[] = {0x01, uint8_t(channel ? 0xE0 : 0xA0), 0};
    SPI.beginTransaction(SPISettings(500000, MSBFIRST, SPI_MODE0));  // at 3.3 V it is too slow for 2 MHz
    for (uint8_t& b : data) b = SPI.transfer(b);
    transfer(off, sizeof(off));  // the radio can't have come in between: this task has the higher priority
    raw = int16_t((data[1] & 0x0F) << 8 | data[2]);
    return true;
  }

  Sum sums_[2];
  int next_ = 0;
};

}  // namespace panel
