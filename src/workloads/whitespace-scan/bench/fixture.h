#ifndef ZVMATCH_WHITESPACE_SCAN_FIXTURE_H
#define ZVMATCH_WHITESPACE_SCAN_FIXTURE_H

#include "../keys.h"
#include "bench.h"

static inline void fill_whitespace(uint8_t *input, size_t count) {
  for (size_t i = 0; i < count; ++i)
    input[i] = whitespace_scan_keys[i % 4];
  input[count / 2] = '{';
}

#endif
