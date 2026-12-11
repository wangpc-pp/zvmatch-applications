#ifndef ZVMATCH_ARM_ANY_FIXTURE_H
#define ZVMATCH_ARM_ANY_FIXTURE_H

#include <stdbool.h>

#include "bench.h"

static inline void fill_arm_search(uint8_t *input, size_t count,
                                   uint8_t keys[16], bool include_hits) {
  uint32_t random = UINT32_C(0xaabbccdd);
  for (size_t i = 0; i < 8; ++i)
    keys[i] = 0xc0 + i;
  for (size_t i = 8; i < 16; ++i)
    keys[i] = keys[0];
  for (size_t i = 0; i < count; ++i)
    input[i] = i % 100 == 99 && include_hits ? keys[i % 8]
                                             : next_random(&random) & 0x7f;
}

#endif
