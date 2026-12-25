#pragma once
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "esphome/components/i2c/i2c.h"
#include "esphome/components/touchscreen/touchscreen.h"

namespace esphome::axs5106l {
// The panel's reset line is shared with the display. Only the display pulses it.
class AXS5106L : public touchscreen::Touchscreen, public i2c::I2CDevice {
 public:
  void setup() override {
    if (!x_raw_max_) x_raw_max_ = display_->get_native_width();
    if (!y_raw_max_) y_raw_max_ = display_->get_native_height();
  }

 protected:
  bool reported_{false};
  void update_touches() override {
    // The LCD reset also resets this controller. Allow time for it to boot.
    if (!reported_ && millis() < 800) return;
    uint8_t data[14]{};
    // Match Seeed's register select + STOP followed by a fresh read transaction.
    const uint8_t reg = 0x01;
    if (!status_comm_check(write(&reg, 1) == i2c::ERROR_OK &&
                           read(data, sizeof(data)) == i2c::ERROR_OK)) return;
    if (!reported_) {
      reported_ = true;
      ESP_LOGI("axs5106l", "Touch controller responded");
    }
    // Only the primary pointer controls LVGL, even when two fingers touch.
    if (data[1] == 0 || data[1] > 2) return;
    const uint16_t x = ((data[2] & 15) << 8) | data[3];
    const uint16_t y = ((data[4] & 15) << 8) | data[5];
    if (x < x_raw_max_ && y < y_raw_max_) add_raw_touch_position_(0, x, y);
  }
};
}  // namespace esphome::axs5106l
