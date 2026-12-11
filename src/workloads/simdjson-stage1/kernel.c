#include "bitmap.h"
#include "keys.h"
#include "workloads.h"

#if (defined(__riscv_vector) && !defined(__riscv_zvmatch)) ||                  \
    defined(ZVMATCH_NEON)
// Each operator has a distinct index under ((byte + 3) mod 256) >> 4.
static const uint8_t operator_table[16] = {
    ',', ',', ',', ':', ',', '[', ']', '{',
    '}', ',', ',', ',', ',', ',', ',', ',',
};
#endif

#if defined(__riscv_vector) || defined(ZVMATCH_SVE2) || defined(ZVMATCH_NEON)
// Whitespace bytes have distinct low nibbles.
static const uint8_t whitespace_table[16] = {
    ' ', ' ',  ' ',  ' ', ' ', ' ',  ' ', ' ',
    ' ', '\t', '\n', ' ', ' ', '\r', ' ', ' ',
};
#endif

#ifdef __riscv_vector
static inline rvv_u8_t load_table(const uint8_t *table) {
  return rvv_load_u8(table, 16);
}

static inline rvv_mask8_t lookup_equal(rvv_u8_t bytes, rvv_u8_t table,
                                       rvv_u8_t index, size_t vl) {
  rvv_u8_t candidate = rvv_gather_u8(table, index, vl);
  // Equality rejects bytes outside the key set that share a table index.
  return rvv_cmpeq_vv_u8(candidate, bytes, vl);
}

static inline rvv_mask8_t lookup_whitespace(rvv_u8_t bytes, rvv_u8_t table,
                                            size_t vl) {
  rvv_u8_t index = rvv_and_vx_u8(bytes, 15, vl);
  return lookup_equal(bytes, table, index, vl);
}
#endif

#if defined(__riscv_vector) && !defined(__riscv_zvmatch)
static inline rvv_mask8_t lookup_operators(rvv_u8_t bytes, rvv_u8_t table,
                                           size_t vl) {
  rvv_u8_t biased = rvv_add_vx_u8(bytes, 3, vl);
  rvv_u8_t index = rvv_srl_vx_u8(biased, 4, vl);
  return lookup_equal(bytes, table, index, vl);
}
#elif defined(ZVMATCH_NEON)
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
#endif

void simdjson_stage1(const uint8_t *input, size_t count, uint8_t *operators,
                     uint8_t *whitespace) {
#ifdef __riscv_vector
#ifdef __riscv_zvmatch
  zvmatch_u8_keys_t operator_keys = prepare_u8_keys(structural_keys, 6);
#else
  rvv_u8_t operator_lookup = load_table(operator_table);
#endif
  rvv_u8_t space_lookup = load_table(whitespace_table);
  size_t vlmax = rvv_setvlmax_e8();
  for (size_t i = 0; i < count;) {
    size_t vl = bitmap_vl(count - i, vlmax);
    rvv_u8_t values = rvv_load_u8(input + i, vl);
#ifdef __riscv_zvmatch
    rvv_mask8_t op = match_u8query(values, operator_keys, vl);
#else
    rvv_mask8_t op = lookup_operators(values, operator_lookup, vl);
#endif
    rvv_mask8_t ws = lookup_whitespace(values, space_lookup, vl);
    rvv_mask_store8(operators + i / 8, op, vl);
    rvv_mask_store8(whitespace + i / 8, ws, vl);
    i += vl;
  }
  clear_bitmap_tail(count, operators, whitespace);
#elif defined(ZVMATCH_SVE2)
  svuint8_t keys = sve_keys_u8(structural_keys, 6);
  svuint8_t space_table = svld1rq_u8(svptrue_b8(), whitespace_table);
  size_t vl = svcntb();
  for (size_t i = 0; i < count; i += vl) {
    size_t lanes = count - i < vl ? count - i : vl;
    svbool_t active = svwhilelt_b8(i, count);
    svuint8_t values = svld1_u8(active, input + i);
    svuint8_t index = svand_n_u8_x(active, values, 15);
    svbool_t op = svmatch_u8(active, values, keys);
    svbool_t ws = svcmpeq_u8(active, values, svtbl_u8(space_table, index));
    sve_store_bitmap(operators + i / 8, op, lanes);
    sve_store_bitmap(whitespace + i / 8, ws, lanes);
  }
#elif defined(ZVMATCH_NEON)
  uint8x16_t operator_lookup = vld1q_u8(operator_table);
  uint8x16_t space_lookup = vld1q_u8(whitespace_table);
  for (size_t i = 0; i < count; i += 16) {
    size_t lanes = count - i < 16 ? count - i : 16;
    uint8x16_t values = neon_load_u8(input + i, lanes);
    uint8x16_t op = neon_lookup_operators(values, operator_lookup);
    uint8x16_t ws = neon_lookup_whitespace(values, space_lookup);
    neon_store_bitmaps(operators + i / 8, whitespace + i / 8, op, ws, lanes);
  }
#else
  scalar_bitmaps(input, count, operators, whitespace, structural_keys, 6,
                 whitespace_keys, 4);
#endif
}
