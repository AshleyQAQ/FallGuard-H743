#ifndef FALLGUARD_IMU_H
#define FALLGUARD_IMU_H

#include "stm32h7xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
  uint32_t time_ms;
  int16_t accel_raw[3];
  int16_t gyro_raw[3];
} imu_sample_t;

typedef struct {
  I2C_HandleTypeDef *bus;
  uint8_t address_7bit;
  uint8_t who_am_i;
  uint8_t ctrl1_xl;
  uint8_t ctrl2_g;
  uint8_t status_bits;
  uint32_t read_error_count;
  uint32_t not_ready_count;
  uint32_t last_bus_error;
  bool ready;
} imu_t;

bool imu_init(imu_t *imu, I2C_HandleTypeDef *bus);
bool imu_read(imu_t *imu, imu_sample_t *sample);

#endif
