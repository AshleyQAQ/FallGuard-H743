#include "fall_detector.h"
#include <stddef.h>
#include <string.h>

static uint32_t square(uint32_t value) { return value * value; }

static uint32_t abs_i16(int16_t value) {
  return value < 0 ? (uint32_t)(-(int32_t)value) : (uint32_t)value;
}

static uint32_t integer_sqrt(uint32_t value) {
  uint32_t result = 0;
  uint32_t bit = 1UL << 30;
  while (bit > value) bit >>= 2;
  while (bit != 0) {
    if (value >= result + bit) {
      value -= result + bit;
      result = (result >> 1) + bit;
    } else {
      result >>= 1;
    }
    bit >>= 2;
  }
  return result;
}

static void set_phase(fall_detector_t *detector, fall_phase_t phase, uint32_t now) {
  detector->phase = phase;
  detector->phase_since_ms = now;
  detector->rest_since_ms = 0;
}

void fall_detector_init(fall_detector_t *detector) {
  if (detector != NULL) memset(detector, 0, sizeof(*detector));
}

void fall_detector_push(fall_detector_t *detector, const fall_motion_sample_t *sample) {
  if (detector == NULL || sample == NULL) return;
  const uint32_t now = sample->time_ms;
  const bool gap = detector->has_sample &&
                   (uint32_t)(now - detector->last_sample_ms) > FG_MAX_SAMPLE_GAP_MS;
  detector->last_sample_ms = now;
  detector->has_sample = true;

  /* Sum squares in raw units first to avoid overflow at the sensor's full scale. */
  uint32_t accel_sq = 0;
  uint32_t gyro_peak_raw = 0;
  for (unsigned i = 0; i < 3; ++i) {
    accel_sq += square(abs_i16(sample->accel_raw[i]));
    const uint32_t gyro = abs_i16(sample->gyro_raw[i]);
    if (gyro > gyro_peak_raw) gyro_peak_raw = gyro;
  }
  detector->accel_mg = (integer_sqrt(accel_sq) * 244U + 500U) / 1000U;
  detector->gyro_peak_dps = (gyro_peak_raw * 175U + 5000U) / 10000U;

  if (gap && (detector->phase == FALL_LOW_G || detector->phase == FALL_IMPACT)) {
    set_phase(detector, FALL_MONITORING, now);
  }
  const bool low_g = detector->accel_mg < FG_LOW_G_MG;
  const bool impact = detector->accel_mg > FG_IMPACT_MG;
  const bool still = detector->accel_mg >= FG_REST_MIN_MG &&
                     detector->accel_mg <= FG_REST_MAX_MG &&
                     detector->gyro_peak_dps < FG_REST_GYRO_DPS;

  switch (detector->phase) {
    case FALL_MONITORING:
      if (low_g) set_phase(detector, FALL_LOW_G, now);
      break;
    case FALL_LOW_G:
      if ((uint32_t)(now - detector->phase_since_ms) > FG_IMPACT_WINDOW_MS) {
        set_phase(detector, FALL_MONITORING, now);
      } else if (impact) {
        set_phase(detector, FALL_IMPACT, now);
      }
      break;
    case FALL_IMPACT:
      if ((uint32_t)(now - detector->phase_since_ms) > FG_REST_WINDOW_MS) {
        set_phase(detector, FALL_MONITORING, now);
      } else if (still) {
        if (detector->rest_since_ms == 0) detector->rest_since_ms = now;
        if ((uint32_t)(now - detector->rest_since_ms) >= FG_REST_HOLD_MS) {
          set_phase(detector, FALL_CONFIRMING, now);
          ++detector->event_count;
        }
      } else {
        detector->rest_since_ms = 0;
      }
      break;
    case FALL_CONFIRMING:
    case FALL_ALARM:
      break;
  }
}

void fall_detector_tick(fall_detector_t *detector, uint32_t now_ms) {
  if (detector == NULL) return;
  if (detector->phase == FALL_CONFIRMING &&
      (uint32_t)(now_ms - detector->phase_since_ms) >= FG_CANCEL_WINDOW_MS) {
    set_phase(detector, FALL_ALARM, now_ms);
  }
}

void fall_detector_cancel(fall_detector_t *detector) {
  if (detector == NULL || detector->phase != FALL_CONFIRMING) return;
  ++detector->cancel_count;
  set_phase(detector, FALL_MONITORING, detector->last_sample_ms);
}

void fall_detector_acknowledge(fall_detector_t *detector) {
  if (detector == NULL || detector->phase != FALL_ALARM) return;
  set_phase(detector, FALL_MONITORING, detector->last_sample_ms);
}
