#ifndef ZVMATCH_JSON_BITMAP_H
#define ZVMATCH_JSON_BITMAP_H

#include <stdbool.h>

#include "workloads.h"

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

// Each operator has a distinct index under ((byte + 3) mod 256) >> 4.
static inline vuint8m1_t load_operator_table(void) {
  static const uint8_t table[16] = {
      ',', ',', ',', ':', ',', '[', ']', '{',
      '}', ',', ',', ',', ',', ',', ',', ',',
  };
  return __riscv_vle8_v_u8m1(table, 16);
}

// Whitespace bytes have distinct low nibbles.
static inline vuint8m1_t load_whitespace_table(void) {
  static const uint8_t table[16] = {
      ' ', ' ',  ' ',  ' ', ' ', ' ',  ' ', ' ',
      ' ', '\t', '\n', ' ', ' ', '\r', ' ', ' ',
  };
  return __riscv_vle8_v_u8m1(table, 16);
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
