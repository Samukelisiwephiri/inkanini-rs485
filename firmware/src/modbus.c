#include "modbus.h"
#include "config.h"
#include "watchdog.h"

uint16_t modbus_crc16(const uint8_t *frame, size_t length) {
  uint16_t crc = 0xFFFFU;

  for (size_t i = 0; i < length; ++i) {
    crc ^= frame[i];
    for (uint8_t bit = 0; bit < 8; ++bit) {
      if ((crc & 1U) != 0U) {
        crc = (uint16_t)((crc >> 1) ^ 0xA001U);
      } else {
        crc >>= 1;
      }
    }
  }
  return crc;
}

static uint8_t valid_crc(const uint8_t *frame, size_t length) {
  if (length < 4U) {
    return 0U;
  }

  uint16_t supplied =
    (uint16_t)frame[length - 2] |
    ((uint16_t)frame[length - 1] << 8);
  return modbus_crc16(frame, length - 2) == supplied;
}

modbus_result_t modbus_validate(const uint8_t *frame, size_t length) {
  if (frame == 0 || length < 4U) {
    return MODBUS_LENGTH_ERROR;
  }
  if (!valid_crc(frame, length)) {
    strike_record();
    return MODBUS_CRC_ERROR;
  }
  if (frame[0] != ALLOWED_SLAVE_ID) {
    strike_record();
    return MODBUS_SLAVE_REJECTED;
  }

  uint8_t function = frame[1];
  if (function == ALLOWED_READ_FUNCTION) {
    return MODBUS_OK;
  }
  if (function == 0x05U || function == 0x06U ||
      function == 0x0FU || function == 0x10U) {
    uint16_t register_address =
      (uint16_t)((uint16_t)frame[2] << 8) | frame[3];
    uint16_t write_value =
      length >= 6U
        ? (uint16_t)((uint16_t)frame[4] << 8) | frame[5]
        : 0U;

    if (register_address == OVEN_TEMP_REGISTER &&
        write_value <= OVEN_MAX_TEMP) {
      return MODBUS_OK;
    }
    if (register_address == MIXER_SPEED_REGISTER &&
        write_value <= MIXER_MAX_RPM) {
      return MODBUS_OK;
    }

    strike_record();
    return MODBUS_WRITE_REJECTED;
  }

  strike_record();
  return MODBUS_FUNCTION_REJECTED;
}
