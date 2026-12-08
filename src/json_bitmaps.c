#include "applications.h"
#include "workloads.h"

#ifdef __riscv_vector
#include <riscv_vector.h>
#ifdef __riscv_zvmatch
#include "zvmatch_keys.h"
#endif
#endif

enum bitmap_kind { STAGE1, KUNPENG, STRINGS, LEMIRE };

#ifdef __riscv_vector
#ifndef __riscv_zvmatch
// Each operator has a distinct index under ((byte + 3) mod 256) >> 4.
static const uint8_t operator_table[16] = {
    ',', ',', ',', ':', ',', '[', ']', '{',
    '}', ',', ',', ',', ',', ',', ',', ',',
};

// Class bits 0 through 4 are brackets/braces, comma, colon, TAB/LF/CR
// and space. A byte belongs only if both nibbles carry that class bit.
static const uint8_t lemire_low[16] = {
    16, 0, 0, 0, 0, 0, 0, 0, 0, 8, 12, 1, 2, 9, 0, 0,
};
static const uint8_t lemire_high[16] = {
    8, 0, 18, 4, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
};
#endif

// Whitespace bytes have distinct low nibbles. The equality after the
// gather rejects any nonmember, including NUL.
static const uint8_t whitespace_table[16] = {
    ' ', ' ',  ' ',  ' ', ' ', ' ',  ' ', ' ',
    ' ', '\t', '\n', ' ', ' ', '\r', ' ', ' ',
};

static inline vbool8_t lookup_equal(vuint8m1_t bytes, vuint8m1_t table,
                                    vuint8m1_t index, size_t vl) {
  vuint8m1_t candidate = __riscv_vrgather_vv_u8m1(table, index, vl);
  return __riscv_vmseq_vv_u8m1_b8(candidate, bytes, vl);
}
#else
static bool contains(uint8_t value, const uint8_t *keys, size_t count) {
  for (size_t i = 0; i < count; ++i)
    if (value == keys[i])
      return true;
  return false;
}
#endif

__attribute__((always_inline)) static inline void
classify(const uint8_t *input, size_t count, uint8_t *a, uint8_t *b,
         enum bitmap_kind kind) {
  size_t bytes = count / 8 + (count % 8 != 0);
#ifdef __riscv_vector
#ifndef __riscv_zvmatch
  vuint8m1_t operators;
  vuint8m1_t low;
  vuint8m1_t high;
  if (kind == STAGE1 || kind == KUNPENG)
    operators = __riscv_vle8_v_u8m1(operator_table, 16);
  if (kind == LEMIRE) {
    low = __riscv_vle8_v_u8m1(lemire_low, 16);
    high = __riscv_vle8_v_u8m1(lemire_high, 16);
  }
#else
  zvmatch_u8_keys_t operator_keys;
  zvmatch_u8_keys_t space_keys;
  if (kind != STRINGS)
    operator_keys = prepare_u8_keys(json_structural_keys, 6);
  if (kind == KUNPENG || kind == LEMIRE)
    space_keys = prepare_u8_keys(json_whitespace_keys, 4);
#if defined(ZVMATCH_VS_ONLY) || defined(ZVMATCH_VX_ONLY)
  zvmatch_u8_keys_t quote_keys;
  zvmatch_u8_keys_t backslash_keys;
  if (kind == STRINGS) {
    quote_keys = prepare_u8_keys(json_quote_escape_keys, 1);
    backslash_keys = prepare_u8_keys(json_quote_escape_keys + 1, 1);
  }
#endif
#endif
  vuint8m1_t spaces;
  if (kind == STAGE1
#ifndef __riscv_zvmatch
      || kind == KUNPENG
#endif
  )
    spaces = __riscv_vle8_v_u8m1(whitespace_table, 16);

  // Every full chunk must end on a byte boundary for vsm.v.
  size_t vlmax = __riscv_vsetvlmax_e8m1();
  for (size_t i = 0; i < count;) {
    size_t remaining = count - i;
    size_t vl = remaining < vlmax ? remaining : vlmax;
    vuint8m1_t values = __riscv_vle8_v_u8m1(input + i, vl);
    vbool8_t first;
    vbool8_t second;
    if (kind == STRINGS) {
#if defined(ZVMATCH_VS_ONLY) || defined(ZVMATCH_VX_ONLY)
      first = match_u8m1(values, quote_keys, vl);
      second = match_u8m1(values, backslash_keys, vl);
#else
      first = __riscv_vmseq_vx_u8m1_b8(values, '"', vl);
      second = __riscv_vmseq_vx_u8m1_b8(values, '\\', vl);
#endif
    } else {
#ifdef __riscv_zvmatch
      first = match_u8m1(values, operator_keys, vl);
      if (kind == STAGE1) {
        vuint8m1_t index = __riscv_vand_vx_u8m1(values, 15, vl);
        second = lookup_equal(values, spaces, index, vl);
      } else {
        second = match_u8m1(values, space_keys, vl);
      }
#else
      vuint8m1_t lo_index = __riscv_vand_vx_u8m1(values, 15, vl);
      if (kind == LEMIRE) {
        vuint8m1_t hi_index = __riscv_vsrl_vx_u8m1(values, 4, vl);
        vuint8m1_t lo = __riscv_vrgather_vv_u8m1(low, lo_index, vl);
        vuint8m1_t hi = __riscv_vrgather_vv_u8m1(high, hi_index, vl);
        vuint8m1_t classes = __riscv_vand_vv_u8m1(lo, hi, vl);
        vuint8m1_t op = __riscv_vand_vx_u8m1(classes, 7, vl);
        first = __riscv_vmsne_vx_u8m1_b8(op, 0, vl);
        second = __riscv_vmsgtu_vx_u8m1_b8(classes, 7, vl);
      } else {
        vuint8m1_t biased = __riscv_vadd_vx_u8m1(values, 3, vl);
        vuint8m1_t index = __riscv_vsrl_vx_u8m1(biased, 4, vl);
        first = lookup_equal(values, operators, index, vl);
        second = lookup_equal(values, spaces, lo_index, vl);
      }
#endif
    }
    __riscv_vsm_v_b8(a + i / 8, first, vl);
    __riscv_vsm_v_b8(b + i / 8, second, vl);
    i += vl;
  }
  if (count % 8 != 0) {
    uint8_t active_bits = (1u << (count % 8)) - 1;
    a[bytes - 1] &= active_bits;
    b[bytes - 1] &= active_bits;
  }
#else
  for (size_t i = 0; i < bytes; ++i) {
    uint8_t first = 0;
    uint8_t second = 0;
    size_t offset = i * 8;
    for (size_t j = 0; j < 8 && j < count - offset; ++j) {
      uint8_t value = input[offset + j];
      bool match_a = kind == STRINGS ? value == '"'
                                     : contains(value, json_structural_keys, 6);
      bool match_b = kind == STRINGS ? value == '\\'
                                     : contains(value, json_whitespace_keys, 4);
      first |= (unsigned)match_a << j;
      second |= (unsigned)match_b << j;
    }
    a[i] = first;
    b[i] = second;
  }
#endif
}

void simdjson_stage1(const uint8_t *input, size_t count, uint8_t *operators,
                     uint8_t *whitespace) {
  classify(input, count, operators, whitespace, STAGE1);
}

void kunpeng_classifier(const uint8_t *input, size_t count, uint8_t *operators,
                        uint8_t *whitespace) {
  classify(input, count, operators, whitespace, KUNPENG);
}

void kunpeng_string_masks(const uint8_t *input, size_t count, uint8_t *quotes,
                          uint8_t *backslashes) {
  classify(input, count, quotes, backslashes, STRINGS);
}

void lemire_classifier(const uint8_t *input, size_t count, uint8_t *operators,
                       uint8_t *whitespace) {
  classify(input, count, operators, whitespace, LEMIRE);
}
