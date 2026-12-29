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

  // LVGL flushes a full frame in strips. Collect positions between strips
  // on the same thread as normal I2C polling. Do not dispatch LVGL events
  // inside a redraw. The touchscreen loop delivers the samples in order.
  void sample_between_strips() {
    if (!reported_ || count_==CAPACITY || millis()-last_read_<8) return;
    Point point{};
    if (!read_point_(point,6)) return;
    if (count_) {
      const auto &last=pending_[(first_+count_-1)%CAPACITY];
      if (!last.down || (point.down && last.x==point.x && last.y==point.y)) return;
    } else if (!point.down && !was_touched_) {
      return;
    }
    pending_[(first_+count_)%CAPACITY]=point;
    ++count_;
    store_.touched=true;
  }

 protected:
  struct Point {
    uint16_t x{}, y{};
    bool down{};
  };
  static constexpr uint8_t CAPACITY=6;
  Point pending_[CAPACITY]{};
  uint8_t first_{}, count_{};
  uint32_t last_read_{};
  bool reported_{false};

  bool read_point_(Point &point, size_t length) {
    last_read_=millis();
    uint8_t data[14]{};
    // A STOP separates the register select from the read. The first six
    // bytes contain the count and both coordinates of the primary pointer.
    const uint8_t reg=0x01;
    if (!status_comm_check(write(&reg,1)==i2c::ERROR_OK &&
                           read(data,length)==i2c::ERROR_OK)) return false;
    if (!reported_) {
      reported_=true;
      ESP_LOGI("axs5106l", "Touch controller responded");
    }
    if (data[1]==0 || data[1]>2) return true;
    point.x=((data[2]&15)<<8)|data[3];
    point.y=((data[4]&15)<<8)|data[5];
    // The raw maximum normalizes to the last pixel, including at the bezel.
    point.down=point.x<=x_raw_max_ && point.y<=y_raw_max_;
    return true;
  }

  void update_touches() override {
    // The LCD reset also resets this controller. Allow time for it to boot.
    if (!reported_ && millis()<800) return;
    Point point{};
    if (count_) {
      point=pending_[first_];
      first_=(first_+1)%CAPACITY;
      --count_;
      // One point per loop preserves ESPHome's deferred press/move/release.
      // Catch up with the live pointer immediately after the last position.
      if (count_ || point.down) store_.touched=true;
    } else if (!read_point_(point,14)) {
      skip_update_=true;
      return;
    }
    if (point.down) add_raw_touch_position_(0,point.x,point.y);
  }
};
}  // namespace esphome::axs5106l
