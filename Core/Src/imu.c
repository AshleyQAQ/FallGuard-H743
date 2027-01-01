#include "imu.h"
#include "lsm6dsox_reg.h"
#include <string.h>

static int32_t bus_write(void *handle, uint8_t reg, uint8_t *data, uint16_t len) {
  imu_t *imu = (imu_t *)handle;
  return HAL_I2C_Mem_Write(imu->bus, (uint16_t)(imu->address_7bit << 1),
                           reg, I2C_MEMADD_SIZE_8BIT, data, len, 50) == HAL_OK ? 0 : -1;
}

static int32_t bus_read(void *handle, uint8_t reg, uint8_t *data, uint16_t len) {
  imu_t *imu = (imu_t *)handle;
  return HAL_I2C_Mem_Read(imu->bus, (uint16_t)(imu->address_7bit << 1),
                          reg, I2C_MEMADD_SIZE_8BIT, data, len, 50) == HAL_OK ? 0 : -1;
}

bool imu_init(imu_t *imu, I2C_HandleTypeDef *bus) {
  if (imu == NULL || bus == NULL) {
    return false;
  }
  memset(imu, 0, sizeof(*imu));
  imu->bus = bus;

  stmdev_ctx_t ctx = {
    .write_reg = bus_write,
    .read_reg = bus_read,
    .mdelay = HAL_Delay,
    .handle = imu,
  };

  /* SA0 may be strapped low or high on the purchased breakout. */
  const uint8_t candidates[] = {0x6A, 0x6B};
  uint8_t id = 0;
  bool found = false;
  for (size_t i = 0; i < sizeof(candidates); ++i) {
    imu->address_7bit = candidates[i];
    id = 0;
    if (lsm6dsox_device_id_get(&ctx, &id) == 0) {
      imu->who_am_i = id;
    }
    if (id == LSM6DSOX_ID) {
      found = true;
      break;
    }
  }
  if (!found) {
    return false;
  }

  if (lsm6dsox_block_data_update_set(&ctx, PROPERTY_ENABLE) != 0 ||
      lsm6dsox_xl_full_scale_set(&ctx, LSM6DSOX_8g) != 0 ||
      lsm6dsox_gy_full_scale_set(&ctx, LSM6DSOX_500dps) != 0 ||
      lsm6dsox_xl_data_rate_set(&ctx, LSM6DSOX_XL_ODR_104Hz) != 0 ||
      lsm6dsox_gy_data_rate_set(&ctx, LSM6DSOX_GY_ODR_104Hz) != 0) {
    return false;
  }
  if (lsm6dsox_read_reg(&ctx, LSM6DSOX_CTRL1_XL, &imu->ctrl1_xl, 1) != 0 ||
      lsm6dsox_read_reg(&ctx, LSM6DSOX_CTRL2_G, &imu->ctrl2_g, 1) != 0) {
    return false;
  }
  imu->ready = true;
  return true;
}

bool imu_read(imu_t *imu, imu_sample_t *sample) {
  if (imu == NULL || sample == NULL || !imu->ready) {
    return false;
  }
  stmdev_ctx_t ctx = {
    .write_reg = bus_write,
    .read_reg = bus_read,
    .mdelay = HAL_Delay,
    .handle = imu,
  };
  lsm6dsox_status_reg_t status = {0};
  if (lsm6dsox_status_reg_get(&ctx, &status) != 0) {
    ++imu->read_error_count;
    imu->last_bus_error = HAL_I2C_GetError(imu->bus);
    return false;
  }
  imu->status_bits = (uint8_t)(status.xlda | (status.gda << 1));
  if (!status.xlda || !status.gda) {
    ++imu->not_ready_count;
    return false;
  }
  if (lsm6dsox_acceleration_raw_get(&ctx, sample->accel_raw) != 0 ||
      lsm6dsox_angular_rate_raw_get(&ctx, sample->gyro_raw) != 0) {
    ++imu->read_error_count;
    imu->last_bus_error = HAL_I2C_GetError(imu->bus);
    return false;
  }
  sample->time_ms = HAL_GetTick();
  return true;
}
