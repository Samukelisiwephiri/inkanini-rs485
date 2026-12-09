#ifndef INKANINI_MODBUS_H
#define INKANINI_MODBUS_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
  MODBUS_OK = 0,
  MODBUS_CRC_ERROR,
  MODBUS_SLAVE_REJECTED,
  MODBUS_FUNCTION_REJECTED,
  MODBUS_WRITE_REJECTED,
  MODBUS_LENGTH_ERROR
} modbus_result_t;

uint16_t modbus_crc16(const uint8_t *frame, size_t length);
modbus_result_t modbus_validate(const uint8_t *frame, size_t length);

#endif
