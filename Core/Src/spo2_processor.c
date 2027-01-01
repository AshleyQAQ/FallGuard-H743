#include "spo2_processor.h"
#include <math.h>
#include <stddef.h>
#include <string.h>

void spo2_processor_init(spo2_processor_t *p) {
  if (p != NULL) memset(p, 0, sizeof(*p));
}

static void invalidate(spo2_processor_t *p) {
  p->count = 0;
  p->index = 0;
  p->since_update = 0;
  p->signal_valid = false;
  p->estimate_percent = 0;
  p->ratio_milli = 0;
}

static void calculate(spo2_processor_t *p) {
  double red_mean = 0.0, ir_mean = 0.0;
  for (unsigned i = 0; i < SPO2_WINDOW_SAMPLES; ++i) {
    red_mean += p->red[i];
    ir_mean += p->ir[i];
  }
  red_mean /= SPO2_WINDOW_SAMPLES;
  ir_mean /= SPO2_WINDOW_SAMPLES;
  if (red_mean < 10000.0 || ir_mean < 10000.0 ||
      red_mean > 250000.0 || ir_mean > 250000.0) { invalidate(p); return; }

  double red_power = 0.0, ir_power = 0.0, covariance = 0.0;
  for (unsigned i = 0; i < SPO2_WINDOW_SAMPLES; ++i) {
    const double r = p->red[i] - red_mean;
    const double v = p->ir[i] - ir_mean;
    red_power += r * r;
    ir_power += v * v;
    covariance += r * v;
  }
  const double red_rms = sqrt(red_power / SPO2_WINDOW_SAMPLES);
  const double ir_rms = sqrt(ir_power / SPO2_WINDOW_SAMPLES);
  /* Require a visible pulsatile component and strongly related wavelengths. */
  if (red_rms < 30.0 || ir_rms < 50.0 ||
      red_rms / red_mean < 0.0003 || ir_rms / ir_mean < 0.0004 ||
      covariance <= 0.0 ||
      covariance * covariance < 0.49 * red_power * ir_power) {
    p->signal_valid = false;
    p->estimate_percent = 0;
    p->ratio_milli = 0;
    return;
  }
  const double ratio = (red_rms / red_mean) / (ir_rms / ir_mean);
  if (ratio < 0.4 || ratio > 1.4) {
    p->signal_valid = false;
    p->estimate_percent = 0;
    p->ratio_milli = 0;
    return;
  }
  /* Demo-only mapping. A real SpO2 curve requires device/optics calibration. */
  double estimate = 110.0 - 25.0 * ratio;
  if (estimate > 100.0) estimate = 100.0;
  if (estimate < 0.0) estimate = 0.0;
  p->ratio_milli = (uint16_t)(ratio * 1000.0 + 0.5);
  p->estimate_percent = (uint8_t)(estimate + 0.5);
  p->signal_valid = true;
}

void spo2_processor_push(spo2_processor_t *p, uint32_t time_ms,
                         uint32_t red, uint32_t ir, bool moving) {
  if (p == NULL) return;
  if (moving || red < 10000U || ir < 10000U ||
      red > 250000U || ir > 250000U ||
      (p->count && (uint32_t)(time_ms - p->last_sample_ms) > 200U)) {
    invalidate(p);
    p->last_sample_ms = time_ms;
    return;
  }
  p->last_sample_ms = time_ms;
  p->red[p->index] = red;
  p->ir[p->index] = ir;
  p->index = (uint16_t)((p->index + 1U) % SPO2_WINDOW_SAMPLES);
  if (p->count < SPO2_WINDOW_SAMPLES) {
    ++p->count;
    if (p->count == SPO2_WINDOW_SAMPLES) {
      p->since_update = 0;
      calculate(p);
      return;
    }
  }
  if (p->count < SPO2_WINDOW_SAMPLES) return;
  if (++p->since_update >= 100U) {
    p->since_update = 0;
    calculate(p);
  }
}

void spo2_processor_tick(spo2_processor_t *p, uint32_t now_ms) {
  if (p && (uint32_t)(now_ms - p->last_sample_ms) > 1000U) invalidate(p);
}
