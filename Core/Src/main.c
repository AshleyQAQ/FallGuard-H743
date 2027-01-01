#include "board.h"
#include "debug_state.h"
#include "fall_detector.h"
#include "fallguard_config.h"
#include "imu.h"
#include "max30102.h"
#include "ppg_processor.h"
#include "spo2_processor.h"
#include "trace_capture.h"
#if FG_ENABLE_UART_LOG
#include <stdio.h>
#endif

static imu_t imu;
static fall_detector_t detector;
static max30102_t ppg_sensor;
static ppg_processor_t ppg;
static spo2_processor_t spo2;
volatile fg_debug_t g_fg_debug = { .state = FG_BOOT };

int main(void) {
  if (!board_init()) {
    g_fg_debug.state = FG_BOARD_ERROR;
    while (1) { /* Keep the debugger attached on an initialization failure. */ }
  }
  g_fg_debug.state = FG_IMU_WAITING;
  fall_detector_init(&detector);
  ppg_processor_init(&ppg);
  spo2_processor_init(&spo2);
  trace_capture_reset();
#if FG_ENABLE_UART_LOG
  board_log("FallGuard H743 boot\r\n");
  board_log("t_ms,ax_raw,ay_raw,az_raw,gx_raw,gy_raw,gz_raw\r\n");
#endif

  uint32_t last_probe = 0;
  uint32_t last_led = 0;
  uint32_t last_sample = 0;
  uint32_t last_data = 0;
  uint32_t last_ppg_probe = 0;
  uint32_t last_ppg_poll = 0;
  uint32_t last_ppg_data = 0;
#if FG_ENABLE_UART_LOG
  uint8_t log_divider = 0;
  char line[128];
#endif

  while (1) {
    const uint32_t now = HAL_GetTick();
    g_fg_debug.uptime_ms = now;
    if (g_fg_debug.command == 1U) {
      fall_detector_cancel(&detector);
      g_fg_debug.command = 0;
    } else if (g_fg_debug.command == 2U) {
      fall_detector_acknowledge(&detector);
      g_fg_debug.command = 0;
    } else if (g_fg_debug.command == 3U) {
      trace_capture_reset();
      g_fg_debug.command = 0;
    }
    fall_detector_tick(&detector, now);
    trace_capture_tick(now);
    ppg_processor_tick(&ppg, now);
    spo2_processor_tick(&spo2, now);
    g_fg_debug.ppg_signal_present = ppg.signal_present;
    g_fg_debug.heart_rate_bpm = ppg.heart_rate_bpm;
    g_fg_debug.heart_rate_valid = ppg.heart_rate_valid;
    g_fg_debug.spo2_estimate_percent = spo2.estimate_percent;
    g_fg_debug.spo2_signal_valid = spo2.signal_valid;
    g_fg_debug.spo2_ratio_milli = spo2.ratio_milli;
    g_fg_debug.fall_phase = (uint32_t)detector.phase;
    g_fg_debug.fall_events = detector.event_count;
    g_fg_debug.cancelled_events = detector.cancel_count;
    g_fg_debug.alarm_countdown_ms = detector.phase == FALL_CONFIRMING ?
      FG_CANCEL_WINDOW_MS - (uint32_t)(now - detector.phase_since_ms) : 0;
    const uint32_t led_period_ms = detector.phase == FALL_ALARM ||
                                   detector.phase == FALL_IMPACT ? 100U :
                                   detector.phase == FALL_CONFIRMING ? 250U : 500U;
    if ((uint32_t)(now - last_led) >= led_period_ms) {
      last_led = now;
      board_led_toggle();
    }

    if (!imu.ready && (g_fg_debug.probe_attempts == 0U ||
                       (uint32_t)(now - last_probe) >= 1000U)) {
      last_probe = now;
      ++g_fg_debug.probe_attempts;
      if (imu_init(&imu, &hi2c1)) {
        last_data = now;
        g_fg_debug.state = FG_IMU_READY;
        g_fg_debug.imu_address_7bit = imu.address_7bit;
        g_fg_debug.imu_who_am_i = imu.who_am_i;
        g_fg_debug.i2c_error = HAL_I2C_ERROR_NONE;
#if FG_ENABLE_UART_LOG
        int n = snprintf(line, sizeof(line), "IMU found at 0x%02X\r\n", imu.address_7bit);
        if (n > 0 && (size_t)n < sizeof(line)) board_log_n(line, (size_t)n);
#endif
      } else {
        g_fg_debug.state = FG_IMU_WAITING;
        g_fg_debug.imu_who_am_i = imu.who_am_i;
        g_fg_debug.i2c_error = HAL_I2C_GetError(&hi2c1);
#if FG_ENABLE_UART_LOG
        board_log("IMU not found; retrying\r\n");
#endif
      }
    }

    if (imu.ready && (uint32_t)(now - last_sample) >= 5U) {
      last_sample = now;
      imu_sample_t sample;
      if (imu_read(&imu, &sample)) {
        /* Use the loop's time base for the timeout check below. A later
           HAL_GetTick() value would underflow when subtracted from now. */
        last_data = now;
        fall_motion_sample_t motion = { .time_ms = sample.time_ms };
        for (unsigned i = 0; i < 3; ++i) {
          motion.accel_raw[i] = sample.accel_raw[i];
          motion.gyro_raw[i] = sample.gyro_raw[i];
        }
        fall_detector_push(&detector, &motion);
        trace_capture_push_imu(sample.time_ms, sample.accel_raw, sample.gyro_raw);
        if (detector.event_count != g_fg_debug.fall_events) {
          trace_capture_trigger(sample.time_ms);
          g_fg_debug.alert_time_ms = sample.time_ms;
          g_fg_debug.alert_heart_rate_bpm = ppg.heart_rate_bpm;
          g_fg_debug.alert_heart_rate_valid = ppg.heart_rate_valid;
          g_fg_debug.alert_ppg_ir_raw = ppg.ir_raw;
        }
        g_fg_debug.fall_phase = (uint32_t)detector.phase;
        g_fg_debug.fall_events = detector.event_count;
        g_fg_debug.accel_mg = detector.accel_mg;
        g_fg_debug.gyro_peak_dps = detector.gyro_peak_dps;
        ++g_fg_debug.sample_count;
        g_fg_debug.last_sample_ms = sample.time_ms;
        for (unsigned i = 0; i < 3; ++i) {
          g_fg_debug.accel_raw[i] = sample.accel_raw[i];
          g_fg_debug.gyro_raw[i] = sample.gyro_raw[i];
        }
#if FG_ENABLE_UART_LOG
        /* Log every fourth sample; sampling remains at the sensor's 104 Hz ODR. */
        if (++log_divider >= 4U) {
          log_divider = 0;
          int n = snprintf(line, sizeof(line), "%lu,%d,%d,%d,%d,%d,%d\r\n",
                           (unsigned long)sample.time_ms,
                           sample.accel_raw[0], sample.accel_raw[1], sample.accel_raw[2],
                           sample.gyro_raw[0], sample.gyro_raw[1], sample.gyro_raw[2]);
          if (n > 0 && (size_t)n < sizeof(line)) board_log_n(line, (size_t)n);
        }
#endif
      }
      g_fg_debug.imu_ctrl1_xl = imu.ctrl1_xl;
      g_fg_debug.imu_ctrl2_g = imu.ctrl2_g;
      g_fg_debug.imu_status_bits = imu.status_bits;
      g_fg_debug.imu_read_error_count = imu.read_error_count;
      g_fg_debug.imu_not_ready_count = imu.not_ready_count;
      g_fg_debug.imu_last_bus_error = imu.last_bus_error;
    }

    if (imu.ready && (uint32_t)(now - last_data) >= 1000U) {
      imu.ready = false;
      g_fg_debug.state = FG_IMU_TIMEOUT;
      g_fg_debug.i2c_error = HAL_I2C_GetError(&hi2c1);
#if FG_ENABLE_UART_LOG
      board_log("IMU data timeout; retrying probe\r\n");
#endif
    }

    if (!ppg_sensor.ready && (g_fg_debug.ppg_probe_attempts == 0U ||
                              (uint32_t)(now - last_ppg_probe) >= 1000U)) {
      last_ppg_probe = now;
      ++g_fg_debug.ppg_probe_attempts;
      if (max30102_init(&ppg_sensor, &hi2c1)) {
        ppg_processor_init(&ppg);
        spo2_processor_init(&spo2);
        last_ppg_data = now;
        g_fg_debug.ppg_state = 1;
        g_fg_debug.ppg_part_id = ppg_sensor.part_id;
      } else {
        g_fg_debug.ppg_state = 0;
        g_fg_debug.ppg_part_id = ppg_sensor.part_id;
        g_fg_debug.ppg_i2c_error = HAL_I2C_GetError(&hi2c1);
      }
    }

    if (ppg_sensor.ready && (uint32_t)(now - last_ppg_poll) >= 20U) {
      last_ppg_poll = now;
      max30102_sample_t batch[MAX30102_POLL_CAPACITY];
      uint8_t count = 0;
      if (!max30102_poll(&ppg_sensor, now, batch, MAX30102_POLL_CAPACITY, &count)) {
        ppg_sensor.ready = false;
        g_fg_debug.ppg_state = 2;
        g_fg_debug.ppg_i2c_error = HAL_I2C_GetError(&hi2c1);
      } else {
        for (uint8_t i = 0; i < count; ++i) {
          const bool moving = imu.ready &&
            (detector.gyro_peak_dps > 60U || detector.accel_mg < 750U ||
             detector.accel_mg > 1250U);
          ppg_processor_push(&ppg, batch[i].time_ms, batch[i].red,
                             batch[i].ir, moving);
          spo2_processor_push(&spo2, batch[i].time_ms, batch[i].red,
                              batch[i].ir, moving);
          trace_capture_push_ppg(batch[i].time_ms, batch[i].red, batch[i].ir);
          last_ppg_data = now;
          g_fg_debug.ppg_red_raw = batch[i].red;
          g_fg_debug.ppg_ir_raw = batch[i].ir;
          g_fg_debug.ppg_ir_filtered = ppg.ir_filtered;
        }
        g_fg_debug.ppg_sample_count = ppg.sample_count;
        g_fg_debug.ppg_overflow_count = ppg_sensor.overflow_count;
      }
    }
    if (ppg_sensor.ready && (uint32_t)(now - last_ppg_data) > 1500U) {
      ppg_sensor.ready = false;
      g_fg_debug.ppg_state = 2;
    }
  }
}
