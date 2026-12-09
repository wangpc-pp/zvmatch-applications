#ifndef ZVMATCH_BENCH_H
#define ZVMATCH_BENCH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "classification.h"

enum { STANDARD_COUNT = 4099 };

enum output_kind { VALUE, DECIMAL, BYTES, HALFWORDS, BITMAPS };

// For every count up to the benchmark's count, run() and reference() must
// return the same value and leave the same bytes in the output buffers.
struct benchmark {
  const char *name;
  size_t count;
  void (*prepare)(void);
  uint64_t (*run)(size_t count);
  uint64_t (*reference)(size_t count);
  enum output_kind output_kind;
  union {
    size_t *digits_consumed;
    uint8_t *bytes;
    uint16_t *halfwords;
    struct {
      uint8_t *first;
      uint8_t *second;
    } bitmaps;
  } output;
};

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

// Plain C building blocks shared by the per-case reference functions.
size_t ref_first_u8(const uint8_t *input, size_t count, const uint8_t *keys,
                    size_t key_count, bool match);
size_t ref_first_u16(const uint16_t *input, size_t count, const uint16_t *keys,
                     size_t key_count, bool match);
void ref_bitmaps(const uint8_t *input, size_t count, uint8_t *first,
                 uint8_t *second, const uint8_t *first_keys,
                 size_t first_key_count, const uint8_t *second_keys,
                 size_t second_key_count);
size_t ref_intersection(const uint16_t *a, size_t a_count, const uint16_t *b,
                        size_t b_count);

#endif
