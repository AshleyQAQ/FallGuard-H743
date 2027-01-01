#include "max30102.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t registers[256];
static uint8_t fifo[32][6];

HAL_StatusTypeDef HAL_I2C_Mem_Read(I2C_HandleTypeDef *bus, uint16_t address,
                                   uint16_t reg, uint16_t reg_size,
                                   uint8_t *data, uint16_t len, uint32_t timeout) {
  (void)bus; (void)reg_size; (void)timeout;
  assert(address == (0x57U << 1));
  if (reg == 0x07 && len == 6) {
    memcpy(data, fifo[registers[0x06] & 31U], 6);
    registers[0x06] = (uint8_t)((registers[0x06] + 1U) & 31U);
  } else {
    for (uint16_t i = 0; i < len; ++i) data[i] = registers[reg + i];
  }
  return HAL_OK;
}

HAL_StatusTypeDef HAL_I2C_Mem_Write(I2C_HandleTypeDef *bus, uint16_t address,
                                    uint16_t reg, uint16_t reg_size,
                                    uint8_t *data, uint16_t len, uint32_t timeout) {
  (void)bus; (void)reg_size; (void)timeout;
  assert(address == (0x57U << 1) && len == 1);
  registers[reg] = reg == 0x09 && (data[0] & 0x40U) ? 0U : data[0];
  return HAL_OK;
}

void HAL_Delay(uint32_t ms) { (void)ms; }

int main(void) {
  I2C_HandleTypeDef bus = {0};
  max30102_t sensor;
  registers[0xFF] = 0x15;
  assert(max30102_init(&sensor, &bus) && sensor.ready);
  assert(registers[0x0A] == 0x27 && registers[0x09] == 0x03);
  fifo[0][0] = 0x01; fifo[0][1] = 0x23; fifo[0][2] = 0x45;
  fifo[0][3] = 0x02; fifo[0][4] = 0x34; fifo[0][5] = 0x56;
  registers[0x04] = 1;
  max30102_sample_t samples[8];
  uint8_t count = 0;
  assert(max30102_poll(&sensor, 1000, samples, 8, &count));
  assert(count == 1 && samples[0].red == 0x12345 && samples[0].ir == 0x23456);
  assert(samples[0].time_ms == 1000 && registers[0x06] == 1);
  registers[0x05] = 2;
  assert(max30102_poll(&sensor, 1020, samples, 8, &count));
  assert(count == 0 && sensor.overflow_count == 2);
  assert(registers[0x04] == 0 && registers[0x05] == 0 && registers[0x06] == 0);
  registers[0xFF] = 0;
  assert(!max30102_init(&sensor, &bus));
  puts("max30102 mock tests passed");
  return 0;
}
