#include "ppg_processor.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void) {
  ppg_processor_t p;
  ppg_processor_init(&p);
  for (uint32_t t = 10; t <= 20000; t += 10) {
    const double phase = 6.283185307179586 * (double)t / 750.0;
    const uint32_t ir = (uint32_t)(60000.0 + 1800.0 * sin(phase));
    ppg_processor_push(&p, t, ir - 7000, ir, false);
  }
  assert(p.signal_present);
  assert(p.heart_rate_valid);
  assert(p.heart_rate_bpm >= 75 && p.heart_rate_bpm <= 85);

  ppg_processor_push(&p, 20010, 53000, 60000, true);
  assert(!p.heart_rate_valid);
  ppg_processor_tick(&p, 24000);
  assert(!p.signal_present && !p.heart_rate_valid);
  puts("ppg processor tests passed");
  return 0;
}
