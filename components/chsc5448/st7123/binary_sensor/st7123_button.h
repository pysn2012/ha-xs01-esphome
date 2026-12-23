#pragma once

#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/core/component.h"
#include "st7123_touchscreen.h"

namespace esphome {
namespace chsc5448 {

class CHSC5448Button : public binary_sensor::BinarySensor, public Component, public CHSC5448ButtonListener, public Parented<CHSC5448Touchscreen> {
 public:
  void set_index(uint8_t index) { this->index_ = index; }
  void setup() override {
    this->parent_->register_button_listener(this);
    this->publish_initial_state(false);
  }
  void dump_config() override {
    LOG_BINARY_SENSOR("", "CHSC5448 Button", this);
    ESP_LOGCONFIG(TAG, "  Index: %u", this->index_);
  }
  void update_button(uint8_t index, bool state) override {
    if (index != this->index_)
      return;
    this->publish_state(state);
  }

 protected:
  uint8_t index_{0};
  static const char *const TAG;
};

}  // namespace chsc5448
}  // namespace esphome