#pragma once

#include <stdint.h>

// Bare ESP-12E ADC: nominal 1 V full scale, 390 kOhm / 100 kOhm divider.
namespace BatteryConfig {
constexpr float ADC_FULL_SCALE_V = 1.0f;
constexpr float DIVIDER_RATIO = 4.9f;
// Calibration: new gain = old gain * multimeter voltage / displayed voltage.
constexpr float CALIBRATION_GAIN = 1.0f;
constexpr float CALIBRATION_OFFSET_V = 0.0f;
constexpr uint32_t SAMPLE_INTERVAL_MS = 100;
constexpr uint32_t PUBLISH_INTERVAL_MS = 1000;
}

class BatteryMonitor {
 public:
  void sample(uint16_t raw) {
    raw_ = raw;
    if (!samples_) filtered_ = raw;
    else filtered_ += (raw - filtered_) * 0.1f;
    if (samples_ < 10) ++samples_;
  }
  bool ready() const { return samples_ >= 10; }
  uint16_t raw() const { return raw_; }
  float filteredRaw() const { return filtered_; }
  float voltage() const {
    return filtered_ / 1023.0f * BatteryConfig::ADC_FULL_SCALE_V *
        BatteryConfig::DIVIDER_RATIO * BatteryConfig::CALIBRATION_GAIN +
        BatteryConfig::CALIBRATION_OFFSET_V;
  }
  bool valid() const {
    // Reject disconnected/shorted input, saturation and implausible 1S readings.
    return ready() && raw_ > 0 && raw_ < 1023 && voltage() >= 2.5f && voltage() <= 4.35f;
  }
  static int percent(float voltage) {
    // Provisional voltage-based estimate for a standard 4.2 V 1S LiPo.
    // Cell type, load and temperature affect the actual remaining capacity.
    const float volts[] = {3.30f,3.50f,3.60f,3.70f,3.75f,3.80f,3.85f,3.90f,4.00f,4.10f,4.20f};
    const int levels[] = {0,5,10,20,30,40,50,60,75,90,100};
    if (voltage <= volts[0]) return 0;
    for (unsigned i=1; i<sizeof(volts)/sizeof(volts[0]); ++i) {
      if (voltage <= volts[i]) return static_cast<int>(levels[i-1] +
          (voltage-volts[i-1])/(volts[i]-volts[i-1])*(levels[i]-levels[i-1]) + 0.5f);
    }
    return 100;
  }
 private:
  uint16_t raw_ = 0;
  unsigned samples_ = 0;
  float filtered_ = 0;
};
