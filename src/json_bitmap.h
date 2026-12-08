#ifndef ZVMATCH_JSON_BITMAP_H
#define ZVMATCH_JSON_BITMAP_H

#include <stdbool.h>

#include "workloads.h"

#if defined(ZVMATCH_NEON) || defined(ZVMATCH_SVE2) || defined(__riscv_vector)
// Each operator has a distinct index under ((byte + 3) mod 256) >> 4.
static inline const uint8_t *json_operator_table(void) {
  static const uint8_t table[16] = {
      ',', ',', ',', ':', ',', '[', ']', '{',
      '}', ',', ',', ',', ',', ',', ',', ',',
  };
  return table;
}

// Whitespace bytes have distinct low nibbles.
static inline const uint8_t *json_whitespace_table(void) {
  static const uint8_t table[16] = {
      ' ', ' ',  ' ',  ' ', ' ', ' ',  ' ', ' ',
      ' ', '\t', '\n', ' ', ' ', '\r', ' ', ' ',
  };
  return table;
}
#endif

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

static inline vuint8m1_t load_operator_table(void) {
  return __riscv_vle8_v_u8m1(json_operator_table(), 16);
}

static inline vuint8m1_t load_whitespace_table(void) {
  return __riscv_vle8_v_u8m1(json_whitespace_table(), 16);
}

static inline vbool8_t lookup_equal(vuint8m1_t bytes, vuint8m1_t table,
                                    vuint8m1_t index, size_t vl) {
  vuint8m1_t candidate = __riscv_vrgather_vv_u8m1(table, index, vl);
  // Equality rejects bytes outside the key set that share a table index.
  return __riscv_vmseq_vv_u8m1_b8(candidate, bytes, vl);
}

static inline vbool8_t lookup_operators(vuint8m1_t bytes, vuint8m1_t table,
                                        size_t vl) {
  vuint8m1_t biased = __riscv_vadd_vx_u8m1(bytes, 3, vl);
  vuint8m1_t index = __riscv_vsrl_vx_u8m1(biased, 4, vl);
  return lookup_equal(bytes, table, index, vl);
}

static inline vbool8_t lookup_whitespace(vuint8m1_t bytes, vuint8m1_t table,
                                         size_t vl) {
  vuint8m1_t index = __riscv_vand_vx_u8m1(bytes, 15, vl);
  return lookup_equal(bytes, table, index, vl);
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

static inline void sve_json_bitmaps(const uint8_t *input, size_t count,
                                    uint8_t *operators, uint8_t *whitespace) {
  svuint8_t operator_keys = sve_keys_u8(json_structural_keys, 6);
  svuint8_t space_keys = sve_keys_u8(json_whitespace_keys, 4);
  size_t vl = svcntb();
  for (size_t i = 0; i < count; i += vl) {
    size_t lanes = count - i < vl ? count - i : vl;
    svbool_t active = svwhilelt_b8(i, count);
    svuint8_t values = svld1_u8(active, input + i);
    svbool_t op = svmatch_u8(active, values, operator_keys);
    svbool_t ws = svmatch_u8(active, values, space_keys);
    sve_store_bitmap(operators + i / 8, op, lanes);
    sve_store_bitmap(whitespace + i / 8, ws, lanes);
  }
}
#elif defined(ZVMATCH_NEON)
#include "arm_match.h"

static inline uint8x16_t neon_lookup_operators(uint8x16_t values,
                                               uint8x16_t table) {
  uint8x16_t biased = vaddq_u8(values, vdupq_n_u8(3));
  return vceqq_u8(values, vqtbl1q_u8(table, vshrq_n_u8(biased, 4)));
}

static inline uint8x16_t neon_lookup_whitespace(uint8x16_t values,
                                                uint8x16_t table) {
  uint8x16_t index = vandq_u8(values, vdupq_n_u8(15));
  return vceqq_u8(values, vqtbl1q_u8(table, index));
}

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

__attribute__((always_inline)) static inline void
scalar_json_bitmaps(const uint8_t *input, size_t count, uint8_t *a, uint8_t *b,
                    bool strings) {
  size_t bytes = count / 8 + (count % 8 != 0);
  for (size_t i = 0; i < bytes; ++i) {
    uint8_t first = 0;
    uint8_t second = 0;
    size_t offset = i * 8;
    for (size_t j = 0; j < 8 && j < count - offset; ++j) {
      uint8_t value = input[offset + j];
      bool match_a =
          strings ? value == '"' : contains_u8(value, json_structural_keys, 6);
      bool match_b =
          strings ? value == '\\' : contains_u8(value, json_whitespace_keys, 4);
      first |= (unsigned)match_a << j;
      second |= (unsigned)match_b << j;
    }
    a[i] = first;
    b[i] = second;
  }
}
#endif

#endif
