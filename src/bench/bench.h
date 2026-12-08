#ifndef ZVMATCH_BENCH_H
#define ZVMATCH_BENCH_H

#include <stddef.h>
#include <stdint.h>

enum { APPLICATION_COUNT = 4099 };

enum output_kind { VALUE, DECIMAL, BYTES, HALFWORDS, BITMAPS };

struct benchmark {
  const char *name;
  size_t count;
  void (*prepare)(void);
  uint64_t (*run)(void);
  enum output_kind output_kind;
  union {
    const size_t *digits_consumed;
    const uint8_t *bytes;
    const uint16_t *halfwords;
    struct {
      const uint8_t *first;
      const uint8_t *second;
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

#endif
