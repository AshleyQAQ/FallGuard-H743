#include "max30102.h"
#include <stddef.h>
#include <string.h>

/* Analog Devices MAX30102 data sheet, register map and FIFO data format. */
#define REG_FIFO_WR_PTR    0x04U
#define REG_OVF_COUNTER    0x05U
#define REG_FIFO_RD_PTR    0x06U
#define REG_FIFO_DATA      0x07U
#define REG_FIFO_CONFIG    0x08U
#define REG_MODE_CONFIG    0x09U
#define REG_SPO2_CONFIG    0x0AU
#define REG_LED1_PA        0x0CU
#define REG_LED2_PA        0x0DU
#define REG_PART_ID        0xFFU
#define EXPECTED_PART_ID   0x15U

static bool read_reg(max30102_t *sensor, uint8_t reg, uint8_t *data, uint16_t length) {
  if (HAL_I2C_Mem_Read(sensor->bus, MAX30102_ADDRESS_7BIT << 1,
                       reg, I2C_MEMADD_SIZE_8BIT, data, length, 50) == HAL_OK) return true;
  ++sensor->bus_error_count;
  return false;
}

static bool write_reg(max30102_t *sensor, uint8_t reg, uint8_t value) {
  if (HAL_I2C_Mem_Write(sensor->bus, MAX30102_ADDRESS_7BIT << 1,
                        reg, I2C_MEMADD_SIZE_8BIT, &value, 1, 50) == HAL_OK) return true;
  ++sensor->bus_error_count;
  return false;
}

bool max30102_init(max30102_t *sensor, I2C_HandleTypeDef *bus) {
  if (sensor == NULL || bus == NULL) return false;
  memset(sensor, 0, sizeof(*sensor));
  sensor->bus = bus;
  if (!read_reg(sensor, REG_PART_ID, &sensor->part_id, 1) ||
      sensor->part_id != EXPECTED_PART_ID) return false;

  if (!write_reg(sensor, REG_MODE_CONFIG, 0x40U)) return false; /* Soft reset. */
  uint8_t mode = 0x40U;
  for (unsigned i = 0; i < 20 && (mode & 0x40U); ++i) {
    HAL_Delay(1);
    if (!read_reg(sensor, REG_MODE_CONFIG, &mode, 1)) return false;
  }
  if (mode & 0x40U) return false;

  /* No averaging/rollover, 100 sps, 4096 nA ADC range, 411 us pulse width. */
  /* LED amplitudes 0x24 are initial values; adjust after raw-signal inspection. */
  if (!write_reg(sensor, REG_FIFO_CONFIG, 0x00U) ||
      !write_reg(sensor, REG_SPO2_CONFIG, 0x27U) ||
      !write_reg(sensor, REG_LED1_PA, 0x24U) ||
      !write_reg(sensor, REG_LED2_PA, 0x24U) ||
      !write_reg(sensor, REG_FIFO_WR_PTR, 0x00U) ||
      !write_reg(sensor, REG_OVF_COUNTER, 0x00U) ||
      !write_reg(sensor, REG_FIFO_RD_PTR, 0x00U) ||
      !write_reg(sensor, REG_MODE_CONFIG, 0x03U)) return false; /* Red + IR. */
  sensor->ready = true;
  return true;
}

bool max30102_poll(max30102_t *sensor, uint32_t now_ms,
                   max30102_sample_t *samples, uint8_t capacity, uint8_t *count) {
  if (count != NULL) *count = 0;
  if (sensor == NULL || !sensor->ready || samples == NULL || count == NULL ||
      capacity == 0) return false;
  if (capacity > MAX30102_POLL_CAPACITY) capacity = MAX30102_POLL_CAPACITY;
  uint8_t pointers[3];
  if (!read_reg(sensor, REG_FIFO_WR_PTR, pointers, sizeof(pointers))) return false;
  const uint8_t write_ptr = pointers[0] & 0x1FU;
  const uint8_t overflow = pointers[1] & 0x1FU;
  const uint8_t read_ptr = pointers[2] & 0x1FU;
  if (overflow != 0U) {
    sensor->overflow_count += overflow;
    /* The FIFO has lost samples; restart it to avoid a false continuous trace. */
    return write_reg(sensor, REG_FIFO_WR_PTR, 0) &&
           write_reg(sensor, REG_OVF_COUNTER, 0) &&
           write_reg(sensor, REG_FIFO_RD_PTR, 0);
  }
  uint8_t available = (uint8_t)((write_ptr - read_ptr) & 0x1FU);
  if (available > capacity) available = capacity;
  for (uint8_t i = 0; i < available; ++i) {
    uint8_t raw[6];
    if (!read_reg(sensor, REG_FIFO_DATA, raw, sizeof(raw))) return false;
    samples[i].red = (((uint32_t)raw[0] << 16) | ((uint32_t)raw[1] << 8) |
                      raw[2]) & 0x3FFFFU;
    samples[i].ir = (((uint32_t)raw[3] << 16) | ((uint32_t)raw[4] << 8) |
                     raw[5]) & 0x3FFFFU;
    samples[i].time_ms = now_ms - (uint32_t)(available - i - 1U) * 10U;
    ++*count;
  }
  return true;
}
