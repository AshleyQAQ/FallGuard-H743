#include "ppg_processor.h"
#include <stddef.h>
#include <string.h>

#define MIN_IR_DC 10000U
#define MIN_PULSE_AMPLITUDE 80U
#define MIN_BEAT_INTERVAL_MS 300U
#define MAX_BEAT_INTERVAL_MS 2000U
#define NO_SIGNAL_TIMEOUT_MS 3000U

static uint32_t absolute_i32(int32_t x) {
  return x < 0 ? (uint32_t)(-(int64_t)x) : (uint32_t)x;
}

static void clear_rate(ppg_processor_t *p) {
  p->heart_rate_valid = false;
  p->heart_rate_bpm = 0;
  p->last_peak_ms = 0;
  p->interval_sum_ms = 0;
  p->interval_count = 0;
  p->interval_index = 0;
  p->peak_armed = false;
}

void ppg_processor_init(ppg_processor_t *p) {
  if (p != NULL) memset(p, 0, sizeof(*p));
}

void ppg_processor_push(ppg_processor_t *p, uint32_t time_ms,
                        uint32_t red, uint32_t ir, bool moving) {
  if (p == NULL) return;
  if (p->sample_count != 0 &&
      (uint32_t)(time_ms - p->last_sample_ms) > 200U) {
    p->ir_baseline = 0;
    p->ir_filtered = 0;
    p->amplitude = 0;
    clear_rate(p);
  }
  p->last_sample_ms = time_ms;
  p->red_raw = red;
  p->ir_raw = ir;
  ++p->sample_count;
  if (p->ir_baseline == 0) p->ir_baseline = (int32_t)ir;
  p->ir_baseline += ((int32_t)ir - p->ir_baseline) / 128;
  p->ir_dc = (uint32_t)p->ir_baseline;
  const int32_t ac = (int32_t)ir - p->ir_baseline;
  p->previous_filtered = p->ir_filtered;
  p->ir_filtered += (ac - p->ir_filtered) / 4;
  const int32_t amplitude_error = (int32_t)absolute_i32(p->ir_filtered) -
                                  (int32_t)p->amplitude;
  p->amplitude = (uint32_t)((int32_t)p->amplitude + amplitude_error / 64);
  p->signal_present = p->ir_dc >= MIN_IR_DC && ir < 0x3F000U;
  if (!p->signal_present) {
    clear_rate(p);
    return;
  }
  if (moving) {
    clear_rate(p);
    return;
  }

  const uint32_t threshold = p->amplitude / 2U > MIN_PULSE_AMPLITUDE ?
                             p->amplitude / 2U : MIN_PULSE_AMPLITUDE;
  /* Require a negative excursion before accepting the next positive peak.
     This rejects repeated local maxima on a slowly rising pulse waveform. */
  if (p->ir_filtered < -(int32_t)threshold) p->peak_armed = true;
  if (!p->peak_armed) return;
  const bool peak = p->previous_filtered > p->ir_filtered &&
                    p->previous_filtered > (int32_t)threshold;
  if (!peak) return;
  p->peak_armed = false;
  if (p->last_peak_ms != 0) {
    const uint32_t interval = (uint32_t)(time_ms - p->last_peak_ms);
    if (interval < MIN_BEAT_INTERVAL_MS) return;
    if (interval > MAX_BEAT_INTERVAL_MS) clear_rate(p);
    else {
      if (p->interval_count == 4) p->interval_sum_ms -= p->intervals_ms[p->interval_index];
      else ++p->interval_count;
      p->intervals_ms[p->interval_index] = (uint16_t)interval;
      p->interval_sum_ms += interval;
      p->interval_index = (uint8_t)((p->interval_index + 1U) % 4U);
      ++p->beat_count;
      if (p->interval_count >= 2) {
        p->heart_rate_bpm = (uint16_t)((60000U * p->interval_count +
                                p->interval_sum_ms / 2U) / p->interval_sum_ms);
        p->heart_rate_valid = true;
      }
    }
  }
  p->last_peak_ms = time_ms;
}

void ppg_processor_tick(ppg_processor_t *p, uint32_t now_ms) {
  if (p == NULL) return;
  if (p->sample_count == 0 ||
      (uint32_t)(now_ms - p->last_sample_ms) > NO_SIGNAL_TIMEOUT_MS) {
    p->signal_present = false;
    clear_rate(p);
  } else if (p->last_peak_ms != 0 &&
             (uint32_t)(now_ms - p->last_peak_ms) > NO_SIGNAL_TIMEOUT_MS) {
    clear_rate(p);
  }
}
