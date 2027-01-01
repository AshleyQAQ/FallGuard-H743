#include "spo2_processor.h"
#include "debug_state.h"
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>

int main(void) {
  spo2_processor_t p;
  spo2_processor_init(&p);
  for (uint32_t t = 10; t <= 5000; t += 10) {
    double phase = 6.283185307179586 * t / 1000.0;
    uint32_t ir = (uint32_t)(120000.0 + 1500.0 * sin(phase));
    uint32_t red = (uint32_t)(100000.0 + 900.0 * sin(phase));
    spo2_processor_push(&p, t, red, ir, false);
  }
  assert(p.signal_valid);
  assert(p.ratio_milli > 680 && p.ratio_milli < 760);
  assert(p.estimate_percent >= 90 && p.estimate_percent <= 95);
  spo2_processor_push(&p, 5010, 100000, 120000, true);
  assert(!p.signal_valid && p.estimate_percent == 0);
  for (uint32_t t = 5020; t <= 10020; t += 10)
    spo2_processor_push(&p, t, 100000, 120000, false);
  assert(!p.signal_valid);
  spo2_processor_tick(&p, 12000);
  assert(!p.signal_valid);
  printf("debug words: %zu %zu %zu; processor tests passed\n",
         offsetof(fg_debug_t, spo2_estimate_percent) / 4,
         offsetof(fg_debug_t, spo2_signal_valid) / 4,
         offsetof(fg_debug_t, spo2_ratio_milli) / 4);
  return 0;
}
