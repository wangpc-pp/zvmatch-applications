#ifndef ZVMATCH_SIMSIMD_FIXTURE_H
#define ZVMATCH_SIMSIMD_FIXTURE_H

#include <stdbool.h>

#include "fixtures.h"

static inline void fill_intersection(uint16_t *a, size_t a_count, uint16_t *b,
                                     size_t b_count, size_t hits) {
  // Spread exactly hits shared IDs across the two sorted, unique sets.
  for (size_t i = 0; i < b_count; ++i)
    b[i] = 2 * i;
  for (size_t i = 0; i < a_count; ++i) {
    size_t index = i * b_count / a_count;
    bool match = (i + 1) * hits / a_count != i * hits / a_count;
    a[i] = 2 * index + !match;
  }
}

#endif
