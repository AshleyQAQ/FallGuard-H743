#ifndef FALLGUARD_DEBUG_STATE_H
#define FALLGUARD_DEBUG_STATE_H

#include <stdint.h>

typedef enum {
  FG_BOOT = 0,
  FG_BOARD_ERROR = 1,
  FG_IMU_WAITING = 2,
  FG_IMU_READY = 3,
  FG_IMU_TIMEOUT = 4
} fg_run_state_t;

/* Add g_fg_debug to STM32CubeIDE's Expressions view during SWD debugging. */
typedef struct {
  uint32_t state;
  uint32_t uptime_ms;
  uint32_t probe_attempts;
  uint32_t sample_count;
  uint32_t last_sample_ms;
  uint32_t i2c_error;
  uint32_t fall_phase;
  uint32_t fall_events;
  uint32_t cancelled_events;
  uint32_t accel_mg;
  uint32_t gyro_peak_dps;
  uint32_t alarm_countdown_ms;
  uint32_t ppg_state; /* 0=waiting, 1=ready, 2=read error/stale */
  uint32_t ppg_probe_attempts;
  uint32_t ppg_sample_count;
  uint32_t ppg_overflow_count;
  uint32_t ppg_i2c_error;
  uint32_t ppg_red_raw;
  uint32_t ppg_ir_raw;
  int32_t ppg_ir_filtered;
  uint32_t ppg_signal_present;
  uint32_t heart_rate_bpm;
  uint32_t heart_rate_valid;
  uint32_t alert_time_ms;
  uint32_t alert_heart_rate_bpm;
  uint32_t alert_heart_rate_valid;
  uint32_t alert_ppg_ir_raw;
  uint8_t ppg_part_id;
  uint32_t command; /* 1=cancel, 2=acknowledge, 3=reset trace capture. */
  uint8_t imu_address_7bit;
  uint8_t imu_who_am_i;
  int16_t accel_raw[3];
  int16_t gyro_raw[3];
  uint32_t imu_ctrl1_xl;
  uint32_t imu_ctrl2_g;
  uint32_t imu_status_bits;
  uint32_t imu_read_error_count;
  uint32_t imu_not_ready_count;
  uint32_t imu_last_bus_error;
  uint32_t spo2_estimate_percent; /* Uncalibrated exploratory estimate. */
  uint32_t spo2_signal_valid;
  uint32_t spo2_ratio_milli;
} fg_debug_t;

extern volatile fg_debug_t g_fg_debug;

#endif
