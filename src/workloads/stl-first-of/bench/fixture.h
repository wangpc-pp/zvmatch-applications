#ifndef ZVMATCH_STL_FIRST_OF_FIXTURE_H
#define ZVMATCH_STL_FIRST_OF_FIXTURE_H

#include "bench.h"

static inline void fill_stl_bytes(uint8_t *input, size_t count, uint8_t *keys,
                                  size_t key_count) {
  for (size_t i = 0; i < key_count; ++i)
    keys[i] = 0xc0 + i;
  for (size_t i = key_count; i < (key_count + 15) / 16 * 16; ++i)
    keys[i] = keys[0];
  for (size_t i = 0; i < count; ++i)
    input[i] = i % 128;
  input[count / 2] = keys[key_count - 1];
}

#endif
