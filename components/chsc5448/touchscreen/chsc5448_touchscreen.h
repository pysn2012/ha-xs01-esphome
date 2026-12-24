#pragma once

#include "esphome/components/i2c/i2c.h"
#include "esphome/components/touchscreen/touchscreen.h"
#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome {
namespace chsc5448 {

static const char *const TAG = "chsc5448.touchscreen";

class CHSC5448Touchscreen : public touchscreen::Touchscreen, public i2c::I2CDevice {
 public:
  void setup() override;
  void update_touches() override;
  void dump_config() override;

  void set_reset_pin(GPIOPin *pin) { this->reset_pin_ = pin; }

 protected:
  bool read_register32_(uint32_t reg, uint8_t *data, size_t len);
  bool write_register32_(uint32_t reg, const uint8_t *data, size_t len);
  bool boot_controller_();

  GPIOPin *reset_pin_{nullptr};
};

}  // namespace chsc5448
}  // namespace esphome
