#include "trace_capture.h"
#include <stddef.h>

volatile fg_trace_state_t g_trace_state;
volatile fg_imu_trace_t g_imu_trace[FG_TRACE_CAPACITY];
volatile fg_ppg_trace_t g_ppg_trace[FG_TRACE_CAPACITY];

void trace_capture_reset(void) {
  g_trace_state.imu_write_index = 0;
  g_trace_state.imu_count = 0;
  g_trace_state.ppg_write_index = 0;
  g_trace_state.ppg_count = 0;
  g_trace_state.trigger_ms = 0;
  g_trace_state.triggered = false;
  g_trace_state.frozen = false;
}

void trace_capture_push_imu(uint32_t time_ms, const int16_t accel_raw[3],
                            const int16_t gyro_raw[3]) {
  if (g_trace_state.frozen || accel_raw == NULL || gyro_raw == NULL) return;
  const uint32_t i = g_trace_state.imu_write_index;
  g_imu_trace[i].time_ms = time_ms;
  for (unsigned axis = 0; axis < 3; ++axis) {
    g_imu_trace[i].accel_raw[axis] = accel_raw[axis];
    g_imu_trace[i].gyro_raw[axis] = gyro_raw[axis];
  }
  g_trace_state.imu_write_index = (i + 1U) % FG_TRACE_CAPACITY;
  if (g_trace_state.imu_count < FG_TRACE_CAPACITY) ++g_trace_state.imu_count;
}

void trace_capture_push_ppg(uint32_t time_ms, uint32_t red, uint32_t ir) {
  if (g_trace_state.frozen) return;
  const uint32_t i = g_trace_state.ppg_write_index;
  g_ppg_trace[i].time_ms = time_ms;
  g_ppg_trace[i].red = red;
  g_ppg_trace[i].ir = ir;
  g_trace_state.ppg_write_index = (i + 1U) % FG_TRACE_CAPACITY;
  if (g_trace_state.ppg_count < FG_TRACE_CAPACITY) ++g_trace_state.ppg_count;
}

void trace_capture_trigger(uint32_t time_ms) {
  if (g_trace_state.triggered || g_trace_state.frozen) return;
  g_trace_state.trigger_ms = time_ms;
  g_trace_state.triggered = true;
}

void trace_capture_tick(uint32_t time_ms) {
  if (g_trace_state.triggered && !g_trace_state.frozen &&
      (uint32_t)(time_ms - g_trace_state.trigger_ms) >= FG_TRACE_POST_EVENT_MS) {
    g_trace_state.frozen = true;
  }
}
