#ifndef FALLGUARD_FALL_DETECTOR_H
#define FALLGUARD_FALL_DETECTOR_H

#include <stdbool.h>
#include <stdint.h>

/* Prototype thresholds. Tune with recordings from the actual wrist and IMU. */
#define FG_LOW_G_MG                650U
#define FG_IMPACT_MG              2200U
#define FG_REST_MIN_MG             800U
#define FG_REST_MAX_MG            1200U
#define FG_REST_GYRO_DPS            40U
#define FG_IMPACT_WINDOW_MS       1500U
#define FG_REST_WINDOW_MS         5000U
#define FG_REST_HOLD_MS            600U
#define FG_CANCEL_WINDOW_MS      15000U
#define FG_MAX_SAMPLE_GAP_MS       150U

typedef enum {
  FALL_MONITORING = 0,
  FALL_LOW_G,
  FALL_IMPACT,
  FALL_CONFIRMING,
  FALL_ALARM
} fall_phase_t;

typedef struct {
  uint32_t time_ms;
  int16_t accel_raw[3]; /* LSM6DSOX at +/-8 g: 0.244 mg/LSB */
  int16_t gyro_raw[3];  /* LSM6DSOX at +/-500 dps: 17.5 mdps/LSB */
} fall_motion_sample_t;

typedef struct {
  fall_phase_t phase;
  uint32_t phase_since_ms;
  uint32_t last_sample_ms;
  uint32_t rest_since_ms;
  uint32_t event_count;
  uint32_t cancel_count;
  uint32_t accel_mg;
  uint32_t gyro_peak_dps;
  bool has_sample;
} fall_detector_t;

void fall_detector_init(fall_detector_t *detector);
void fall_detector_push(fall_detector_t *detector, const fall_motion_sample_t *sample);
void fall_detector_tick(fall_detector_t *detector, uint32_t now_ms);
void fall_detector_cancel(fall_detector_t *detector);
void fall_detector_acknowledge(fall_detector_t *detector);

#endif
