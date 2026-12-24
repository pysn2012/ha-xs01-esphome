#include "chsc5448_touchscreen.h"

#include <array>
#include <cstring>

namespace esphome {
namespace chsc5448 {

static const uint32_t CHSC_BOOT_HEADER = 0x20000014;
static const uint32_t CHSC_BOOT_STATUS = 0x20000018;
static const uint32_t CHSC_TOUCH_DATA = 0x2000002C;
static const uint32_t CHSC_SIGNATURE = 0x43534843;
static const uint32_t CHSC_BOOT_ERROR = 0x4F525245;
static const size_t CHSC_MAX_TOUCHES = 10;
static const size_t CHSC_REPORT_SIZE = 56;
static const size_t CHSC_POINT_SIZE = 5;

bool CHSC5448Touchscreen::read_register32_(uint32_t reg, uint8_t *data, size_t len) {
  uint8_t address[4] = {
      static_cast<uint8_t>(reg >> 24),
      static_cast<uint8_t>(reg >> 16),
      static_cast<uint8_t>(reg >> 8),
      static_cast<uint8_t>(reg),
  };
  return this->write_read(address, sizeof(address), data, len) == i2c::ERROR_OK;
}

bool CHSC5448Touchscreen::write_register32_(uint32_t reg, const uint8_t *data, size_t len) {
  std::array<uint8_t, 16> buffer{};
  if (len > buffer.size() - 4)
    return false;
  buffer[0] = static_cast<uint8_t>(reg >> 24);
  buffer[1] = static_cast<uint8_t>(reg >> 16);
  buffer[2] = static_cast<uint8_t>(reg >> 8);
  buffer[3] = static_cast<uint8_t>(reg);
  std::memcpy(buffer.data() + 4, data, len);
  return this->write(buffer.data(), len + 4) == i2c::ERROR_OK;
}

bool CHSC5448Touchscreen::boot_controller_() {
  if (this->reset_pin_ != nullptr) {
    this->reset_pin_->setup();
    this->reset_pin_->digital_write(false);
    delay(30);
    this->reset_pin_->digital_write(true);
    delay(6);
  }

  const uint8_t zeroes[4] = {0, 0, 0, 0};
  if (!this->write_register32_(CHSC_BOOT_STATUS, zeroes, sizeof(zeroes)))
    return false;

  for (uint8_t attempt = 0; attempt < 20; attempt++) {
    delay(12);
    uint8_t header[12]{};
    if (!this->read_register32_(CHSC_BOOT_HEADER, header, sizeof(header)))
      continue;
    uint32_t signature = static_cast<uint32_t>(header[4]) |
                         (static_cast<uint32_t>(header[5]) << 8) |
                         (static_cast<uint32_t>(header[6]) << 16) |
                         (static_cast<uint32_t>(header[7]) << 24);
    if (signature == CHSC_SIGNATURE) {
      uint16_t firmware_version =
          static_cast<uint16_t>(header[0]) | (static_cast<uint16_t>(header[1]) << 8);
      ESP_LOGI(TAG, "Firmware ready: fw_ver=%u, sig=CHSC", firmware_version);
      return true;
    }
    if (signature == CHSC_BOOT_ERROR) {
      ESP_LOGE(TAG, "Boot self-check failed (ERRO); refusing to flash controller");
      return false;
    }
  }
  return false;
}

void CHSC5448Touchscreen::setup() {
  if (!this->boot_controller_()) {
    this->status_set_error(LOG_STR("CHSC5448 did not respond after reset"));
    this->mark_failed();
    return;
  }
  if (this->x_raw_max_ == this->x_raw_min_ && this->display_ != nullptr)
    this->x_raw_max_ = this->display_->get_native_width();
  if (this->y_raw_max_ == this->y_raw_min_ && this->display_ != nullptr)
    this->y_raw_max_ = this->display_->get_native_height();
  this->status_clear_error();
}

void CHSC5448Touchscreen::update_touches() {
  uint8_t report[CHSC_REPORT_SIZE]{};
  if (!this->read_register32_(CHSC_TOUCH_DATA, report, sizeof(report))) {
    this->status_set_warning();
    return;
  }
  if (report[0] == 0xFC || report[0] == 0xFD || report[0] == 0xFE)
    return;

  uint8_t contact_count = report[1] & 0x0F;
  if (contact_count == 0 || contact_count > CHSC_MAX_TOUCHES)
    return;

  uint16_t seen = 0;
  for (size_t index = 0; index < CHSC_MAX_TOUCHES; index++) {
    const uint8_t *point = report + 2 + index * CHSC_POINT_SIZE;
    uint8_t id = point[4] & 0x0F;
    uint8_t event = point[4] >> 4;
    if (id == 0x0F)
      continue;
    if (id >= CHSC_MAX_TOUCHES || (seen & (1U << id)) ||
        (event != 0 && event != 8 && event != 4))
      return;
    seen |= static_cast<uint16_t>(1U << id);
  }

  uint8_t active = 0;
  for (size_t index = 0; index < CHSC_MAX_TOUCHES; index++) {
    const uint8_t *point = report + 2 + index * CHSC_POINT_SIZE;
    uint8_t id = point[4] & 0x0F;
    uint8_t event = point[4] >> 4;
    if (id == 0x0F || event == 4)
      continue;
    int16_t x = static_cast<int16_t>(point[0] | ((point[3] & 0x0F) << 8));
    int16_t y = static_cast<int16_t>(point[1] | ((point[3] >> 4) << 8));
    this->add_raw_touch_position_(id, x, y, point[2]);
    active++;
  }
  if (active > 0)
    this->status_clear_warning();
}

void CHSC5448Touchscreen::dump_config() {
  ESP_LOGCONFIG(TAG, "CHSC5448 Touchscreen:");
  ESP_LOGCONFIG(TAG, "  Address: 0x%02X", this->address_);
  LOG_PIN("  Reset Pin: ", this->reset_pin_);
  ESP_LOGCONFIG(TAG, "  X Calibration: [%d, %d]", this->x_raw_min_, this->x_raw_max_);
  ESP_LOGCONFIG(TAG, "  Y Calibration: [%d, %d]", this->y_raw_min_, this->y_raw_max_);
  ESP_LOGCONFIG(TAG, "  Polling mode: 50 ms");
  LOG_I2C_DEVICE(this);
}

}  // namespace chsc5448
}  // namespace esphome
