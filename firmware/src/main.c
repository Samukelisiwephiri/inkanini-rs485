#include "config.h"
#include "modbus.h"
#include "watchdog.h"

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>
#include <stdio.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <util/delay.h>
#include <util/setbaud.h>

#define RX_BUFFER_SIZE 64U

static volatile uint8_t rx_buffer[RX_BUFFER_SIZE];
static volatile uint8_t rx_length;
static volatile uint8_t frame_ready;

ISR(USART_RX_vect) {
  uint8_t byte = UDR0;
  if (!frame_ready && rx_length < RX_BUFFER_SIZE) {
    rx_buffer[rx_length++] = byte;
  }
}

static void uart_init(void) {
  UBRR0H = UBRRH_VALUE;
  UBRR0L = UBRRL_VALUE;
#if USE_2X
  UCSR0A |= (1U << U2X0);
#else
  UCSR0A &= ~(1U << U2X0);
#endif
  UCSR0B = (1U << RXEN0) | (1U << TXEN0) | (1U << RXCIE0);
  UCSR0C = (1U << UCSZ01) | (1U << UCSZ00);
}

static void rs485_tx(const uint8_t *data, uint8_t length) {
  DDRD |= (1U << RS485_DE_PIN) | (1U << RS485_RE_PIN);
  PORTD |= (1U << RS485_DE_PIN);
  PORTD &= ~(1U << RS485_RE_PIN);

  for (uint8_t i = 0; i < length; ++i) {
    while (!(UCSR0A & (1U << UDRE0))) {}
    UDR0 = data[i];
  }
  while (!(UCSR0A & (1U << TXC0))) {}
  PORTD &= ~(1U << RS485_DE_PIN);
  PORTD |= (1U << RS485_RE_PIN);
}

static void emit_json(const uint8_t *frame, uint8_t length,
                      modbus_result_t result) {
  char response[160];
  snprintf(response, sizeof(response),
    "{\"verdict\":\"%s\",\"type\":\"%s\",\"reason\":\"%s\",\"strikes\":%u}",
    result == MODBUS_OK ? "PASSED" : "BLOCKED",
    result == MODBUS_OK ? "normal" :
      result == MODBUS_CRC_ERROR ? "corrupt" : "override",
    result == MODBUS_OK ? "Validated Modbus request" :
      result == MODBUS_CRC_ERROR ? "Modbus CRC16 error" :
      result == MODBUS_WRITE_REJECTED ? "Unauthorized write or value" :
      "Rejected Modbus frame",
    (unsigned int)strike_count_get());

  rs485_tx((const uint8_t *)response, (uint8_t)snprintf(
    response, sizeof(response),
    "{\"verdict\":\"%s\",\"type\":\"%s\",\"reason\":\"%s\",\"strikes\":%u}",
    result == MODBUS_OK ? "PASSED" : "BLOCKED",
    result == MODBUS_OK ? "normal" :
      result == MODBUS_CRC_ERROR ? "corrupt" : "override",
    result == MODBUS_OK ? "Validated Modbus request" :
      result == MODBUS_CRC_ERROR ? "Modbus CRC16 error" :
      result == MODBUS_WRITE_REJECTED ? "Unauthorized write or value" :
      "Rejected Modbus frame",
    (unsigned int)strike_count_get()));
  (void)frame;
  (void)length;
}

int main(void) {
  uart_init();
  watchdog_init();
  sei();

  uint16_t silence_ticks = 0U;
  while (1) {
    watchdog_reset();

    if (rx_length > 0U) {
      _delay_us(350U);
      ++silence_ticks;
      if (silence_ticks >= 10U) {
        frame_ready = 1U;
        modbus_result_t result =
          modbus_validate((const uint8_t *)rx_buffer, rx_length);
        emit_json((const uint8_t *)rx_buffer, rx_length, result);
        rx_length = 0U;
        frame_ready = 0U;
        silence_ticks = 0U;
      }
    } else {
      silence_ticks = 0U;
    }
  }
}
