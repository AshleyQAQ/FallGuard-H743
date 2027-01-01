#include "fall_detector.h"
#include <assert.h>
#include <stdio.h>

static void feed(fall_detector_t *detector, uint32_t time_ms,
                 int16_t z_raw, int16_t gyro_raw) {
  fall_motion_sample_t sample = {
    .time_ms = time_ms,
    .accel_raw = {0, 0, z_raw},
    .gyro_raw = {gyro_raw, 0, 0},
  };
  fall_detector_push(detector, &sample);
}

int main(void) {
  fall_detector_t d;
  fall_detector_init(&d);
  for (uint32_t t = 10; t <= 2000; t += 10) feed(&d, t, 4098, 100);
  assert(d.phase == FALL_MONITORING && d.event_count == 0);

  feed(&d, 2010, 1800, 100);
  assert(d.phase == FALL_LOW_G);
  feed(&d, 3520, 4098, 100);
  assert(d.phase == FALL_MONITORING);

  feed(&d, 3530, 1800, 100);
  feed(&d, 3540, 11000, 100);
  assert(d.phase == FALL_IMPACT && d.phase_since_ms == 3540);
  for (uint32_t t = 3550; t <= 5060; t += 10) {
    feed(&d, t, 4098, 100);
    if (t < 4150) assert(d.phase == FALL_IMPACT);
    if (t == 4150) assert(d.phase == FALL_CONFIRMING);
  }
  assert(d.phase == FALL_CONFIRMING && d.event_count == 1);
  fall_detector_cancel(&d);
  assert(d.phase == FALL_MONITORING && d.cancel_count == 1);

  feed(&d, 5070, 1800, 100);
  feed(&d, 5080, 11000, 100);
  for (uint32_t t = 5090; t <= 6600; t += 10) feed(&d, t, 4098, 100);
  assert(d.phase == FALL_CONFIRMING && d.event_count == 2);
  const uint32_t due = d.phase_since_ms + FG_CANCEL_WINDOW_MS;
  fall_detector_tick(&d, due - 1);
  assert(d.phase == FALL_CONFIRMING);
  fall_detector_tick(&d, due);
  assert(d.phase == FALL_ALARM);
  fall_detector_acknowledge(&d);
  assert(d.phase == FALL_MONITORING);

  feed(&d, due + 10, 1800, 100);
  feed(&d, due + 200, 11000, 100); /* Broken sample stream cannot confirm impact. */
  assert(d.phase == FALL_MONITORING);
  puts("fall detector tests passed");
  return 0;
}
