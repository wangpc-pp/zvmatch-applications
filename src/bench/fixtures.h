#ifndef ZVMATCH_BENCH_FIXTURES_H
#define ZVMATCH_BENCH_FIXTURES_H

#include <stddef.h>
#include <stdint.h>

static inline uint32_t next_random(uint32_t *state) {
  uint32_t x = *state;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  *state = x;
  return x;
}

void repeat_text(uint8_t *input, size_t count, const char *sample);
void fill_json(uint8_t *input, size_t count);
void fill_halfwords(uint16_t *input, size_t count, const uint16_t *keys,
                    size_t key_count);

#endif
