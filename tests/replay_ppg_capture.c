#include "ppg_processor.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct { uint32_t time_ms, red, ir; } record_t;

int main(int argc, char **argv) {
  if (argc != 3) {
    fprintf(stderr, "usage: replay_ppg_capture <binary capture> <write index>\n");
    return 2;
  }
  const unsigned write_index = (unsigned)strtoul(argv[2], NULL, 0);
  if (write_index >= 512) return 2;
  FILE *file = fopen(argv[1], "rb");
  if (file == NULL) return 2;
  record_t records[512];
  const size_t count = fread(records, sizeof(records[0]), 512, file);
  fclose(file);
  if (count != 512) return 2;

  ppg_processor_t p;
  ppg_processor_init(&p);
  uint8_t previous_beats = 0;
  for (unsigned i = 0; i < 512; ++i) {
    const record_t *r = &records[(write_index + i) % 512];
    ppg_processor_push(&p, r->time_ms, r->red, r->ir, false);
    if (p.beat_count != previous_beats) {
      printf("beat at %lu ms, bpm=%u, valid=%u\n",
             (unsigned long)r->time_ms, p.heart_rate_bpm,
             (unsigned)p.heart_rate_valid);
      previous_beats = p.beat_count;
    }
  }
  printf("final bpm=%u, valid=%u, beats=%u\n", p.heart_rate_bpm,
         (unsigned)p.heart_rate_valid, (unsigned)p.beat_count);
  return 0;
}
