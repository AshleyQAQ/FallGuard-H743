#ifndef FALLGUARD_SPO2_PROCESSOR_H
#define FALLGUARD_SPO2_PROCESSOR_H

#include <stdbool.h>
#include <stdint.h>

#define SPO2_WINDOW_SAMPLES 400U

typedef struct {
  uint32_t red[SPO2_WINDOW_SAMPLES];
  uint32_t ir[SPO2_WINDOW_SAMPLES];
  uint16_t index;
  uint16_t count;
  uint16_t since_update;
  uint32_t last_sample_ms;
  uint8_t estimate_percent; /* Exploratory, uncalibrated ratio-of-ratios. */
  uint16_t ratio_milli;
  bool signal_valid;
} spo2_processor_t;

void spo2_processor_init(spo2_processor_t *p);
void spo2_processor_push(spo2_processor_t *p, uint32_t time_ms,
                         uint32_t red, uint32_t ir, bool moving);
void spo2_processor_tick(spo2_processor_t *p, uint32_t now_ms);

#endif
