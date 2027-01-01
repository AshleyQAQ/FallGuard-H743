#ifndef FALLGUARD_PPG_PROCESSOR_H
#define FALLGUARD_PPG_PROCESSOR_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
  uint32_t sample_count;
  uint32_t last_sample_ms;
  uint32_t last_peak_ms;
  uint32_t red_raw;
  uint32_t ir_raw;
  uint32_t ir_dc;
  uint32_t amplitude;
  uint16_t heart_rate_bpm;
  uint8_t beat_count;
  bool signal_present;
  bool heart_rate_valid;
  bool peak_armed;
  int32_t ir_baseline;
  int32_t ir_filtered;
  int32_t previous_filtered;
  uint32_t interval_sum_ms;
  uint16_t intervals_ms[4];
  uint8_t interval_index;
  uint8_t interval_count;
} ppg_processor_t;

void ppg_processor_init(ppg_processor_t *processor);
/* Heart rate is experimental; motion suppresses peak acceptance. */
void ppg_processor_push(ppg_processor_t *processor, uint32_t time_ms,
                        uint32_t red, uint32_t ir, bool moving);
void ppg_processor_tick(ppg_processor_t *processor, uint32_t now_ms);

#endif
