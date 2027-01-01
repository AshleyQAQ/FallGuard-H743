#ifndef FALLGUARD_MAX30102_H
#define FALLGUARD_MAX30102_H

#include "stm32h7xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

#define MAX30102_ADDRESS_7BIT 0x57U
#define MAX30102_SAMPLES_PER_SECOND 100U
#define MAX30102_POLL_CAPACITY 8U

typedef struct {
  uint32_t time_ms;
  uint32_t red;
  uint32_t ir;
} max30102_sample_t;

typedef struct {
  I2C_HandleTypeDef *bus;
  uint8_t part_id;
  bool ready;
  uint32_t overflow_count;
  uint32_t bus_error_count;
} max30102_t;

bool max30102_init(max30102_t *sensor, I2C_HandleTypeDef *bus);
/* Returns true if the I2C transaction succeeded; count may be zero. */
bool max30102_poll(max30102_t *sensor, uint32_t now_ms,
                   max30102_sample_t *samples, uint8_t capacity, uint8_t *count);

#endif
