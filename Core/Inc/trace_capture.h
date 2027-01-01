#ifndef FALLGUARD_TRACE_CAPTURE_H
#define FALLGUARD_TRACE_CAPTURE_H

#include <stdbool.h>
#include <stdint.h>

#define FG_TRACE_CAPACITY 512U
#define FG_TRACE_POST_EVENT_MS 3000U

typedef struct {
  uint32_t time_ms;
  int16_t accel_raw[3];
  int16_t gyro_raw[3];
} fg_imu_trace_t;

typedef struct {
  uint32_t time_ms;
  uint32_t red;
  uint32_t ir;
} fg_ppg_trace_t;

typedef struct {
  uint32_t imu_write_index;
  uint32_t imu_count;
  uint32_t ppg_write_index;
  uint32_t ppg_count;
  uint32_t trigger_ms;
  bool triggered;
  bool frozen;
} fg_trace_state_t;

extern volatile fg_trace_state_t g_trace_state;
extern volatile fg_imu_trace_t g_imu_trace[FG_TRACE_CAPACITY];
extern volatile fg_ppg_trace_t g_ppg_trace[FG_TRACE_CAPACITY];

void trace_capture_reset(void);
void trace_capture_push_imu(uint32_t time_ms, const int16_t accel_raw[3],
                            const int16_t gyro_raw[3]);
void trace_capture_push_ppg(uint32_t time_ms, uint32_t red, uint32_t ir);
void trace_capture_trigger(uint32_t time_ms);
void trace_capture_tick(uint32_t time_ms);

#endif
