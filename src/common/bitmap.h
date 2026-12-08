#ifndef ZVMATCH_BITMAP_H
#define ZVMATCH_BITMAP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef __riscv_vector
#include <riscv_vector.h>
#ifdef __riscv_zvmatch
#include "zvmatch_keys.h"
#endif

// Every full chunk must end on a byte boundary for vsm.v.
static inline size_t bitmap_vl(size_t remaining, size_t vlmax) {
  return remaining < vlmax ? remaining : vlmax;
}

static inline void clear_bitmap_tail(size_t count, uint8_t *a, uint8_t *b) {
  if (count % 8 != 0) {
    uint8_t active_bits = (1u << (count % 8)) - 1;
    a[count / 8] &= active_bits;
    b[count / 8] &= active_bits;
  }
}
#elif defined(ZVMATCH_SVE2)
#include "arm_match.h"

static inline void sve_store_bitmap(uint8_t *output, svbool_t hits,
                                    size_t lanes) {
  if (lanes == svcntb()) {
    __asm__ volatile("str %1, [%0]" ::"r"(output), "Upa"(hits) : "memory");
  } else {
    // STR writes the whole predicate. The SVE maximum is 2048 bits.
    // Limit the final copy to the bytes covered by the predicated load.
    uint8_t tail[256 / 8];
    __asm__ volatile("str %1, [%0]" ::"r"(tail), "Upa"(hits) : "memory");
    memcpy(output, tail, (lanes + 7) / 8);
  }
}

static inline void sve_bitmaps(const uint8_t *input, size_t count, uint8_t *a,
                               uint8_t *b, const uint8_t *a_keys,
                               size_t a_key_count, const uint8_t *b_keys,
                               size_t b_key_count) {
  svuint8_t a_block = sve_keys_u8(a_keys, a_key_count);
  svuint8_t b_block = sve_keys_u8(b_keys, b_key_count);
  size_t vl = svcntb();
  for (size_t i = 0; i < count; i += vl) {
    size_t lanes = count - i < vl ? count - i : vl;
    svbool_t active = svwhilelt_b8(i, count);
    svuint8_t values = svld1_u8(active, input + i);
    sve_store_bitmap(a + i / 8, svmatch_u8(active, values, a_block), lanes);
    sve_store_bitmap(b + i / 8, svmatch_u8(active, values, b_block), lanes);
  }
}
#elif defined(ZVMATCH_NEON)
#include "arm_match.h"

static inline void neon_store_bitmaps(uint8_t *a, uint8_t *b, uint8x16_t first,
                                      uint8x16_t second, size_t lanes) {
  static const uint8_t weights[16] = {
      1, 2, 4, 8, 16, 32, 64, 128, 1, 2, 4, 8, 16, 32, 64, 128,
  };
  uint8x16_t bits = vld1q_u8(weights);
  uint8x16_t sums = vpaddq_u8(vandq_u8(first, bits), vandq_u8(second, bits));
  sums = vpaddq_u8(sums, sums);
  sums = vpaddq_u8(sums, sums);
  unsigned active = (1u << lanes) - 1;
  a[0] = (uint8_t)(vgetq_lane_u8(sums, 0) & active);
  b[0] = (uint8_t)(vgetq_lane_u8(sums, 2) & active);
  if (lanes > 8) {
    a[1] = (uint8_t)(vgetq_lane_u8(sums, 1) & (active >> 8));
    b[1] = (uint8_t)(vgetq_lane_u8(sums, 3) & (active >> 8));
  }
}
#else
#include "classification.h"

static inline void scalar_bitmaps(const uint8_t *input, size_t count,
                                  uint8_t *a, uint8_t *b, const uint8_t *a_keys,
                                  size_t a_key_count, const uint8_t *b_keys,
                                  size_t b_key_count) {
  size_t bytes = count / 8 + (count % 8 != 0);
  for (size_t i = 0; i < bytes; ++i) {
    uint8_t first = 0;
    uint8_t second = 0;
    size_t offset = i * 8;
    for (size_t j = 0; j < 8 && j < count - offset; ++j) {
      uint8_t value = input[offset + j];
      first |= (unsigned)contains_u8(value, a_keys, a_key_count) << j;
      second |= (unsigned)contains_u8(value, b_keys, b_key_count) << j;
    }
    a[i] = first;
    b[i] = second;
  }
}
#endif

#endif
