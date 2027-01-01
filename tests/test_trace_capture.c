#include "trace_capture.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
  const int16_t accel[3] = {1, 2, 3};
  const int16_t gyro[3] = {4, 5, 6};
  trace_capture_reset();
  for (uint32_t i = 0; i < FG_TRACE_CAPACITY + 7U; ++i) {
    trace_capture_push_imu(i * 10U, accel, gyro);
    trace_capture_push_ppg(i * 10U, i, i + 1U);
  }
  assert(g_trace_state.imu_count == FG_TRACE_CAPACITY);
  assert(g_trace_state.ppg_count == FG_TRACE_CAPACITY);
  assert(g_trace_state.imu_write_index == 7U);
  assert(g_imu_trace[6].time_ms == (FG_TRACE_CAPACITY + 6U) * 10U);
  trace_capture_trigger(6000);
  trace_capture_tick(8999);
  assert(!g_trace_state.frozen);
  trace_capture_tick(9000);
  assert(g_trace_state.frozen);
  const uint32_t write_index = g_trace_state.imu_write_index;
  trace_capture_push_imu(9010, accel, gyro);
  assert(g_trace_state.imu_write_index == write_index);
  trace_capture_reset();
  assert(!g_trace_state.frozen && g_trace_state.imu_count == 0);
  puts("trace capture tests passed");
  return 0;
}
