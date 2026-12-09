#include "watchdog.h"
#include "config.h"

#include <avr/io.h>
#include <avr/wdt.h>

static volatile uint8_t strike_count;

void watchdog_init(void) {
  DDRC |= (1U << RELAY_TRIP_PIN);
  DDRC |= (1U << WATCHDOG_LED_PIN);
  strike_count = 0U;
  wdt_enable(WDTO_2S);
  relay_reset();
}

void watchdog_reset(void) {
  wdt_reset();
}

void relay_trip(void) {
  PORTC |= (1U << RELAY_TRIP_PIN);
  PORTC |= (1U << WATCHDOG_LED_PIN);
}

void relay_reset(void) {
  PORTC &= ~(1U << RELAY_TRIP_PIN);
  PORTC &= ~(1U << WATCHDOG_LED_PIN);
  strike_count = 0U;
}

void strike_record(void) {
  if (strike_count < 255U) {
    ++strike_count;
  }
  if (strike_count >= MAX_WRITE_STRIKES) {
    relay_trip();
  }
}

uint8_t strike_count_get(void) {
  return strike_count;
}
