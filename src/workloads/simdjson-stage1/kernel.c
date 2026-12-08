#include "bitmap.h"
#include "workloads.h"

#if defined(__riscv_zvmatch) || defined(ZVMATCH_SVE2) ||                       \
    (!defined(__riscv_vector) && !defined(ZVMATCH_NEON))
static const uint8_t structural_keys[8] = {'{', '}', '[', ']',
                                           ',', ':', '{', '{'};
#endif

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

#if !defined(__riscv_vector) && !defined(ZVMATCH_SVE2) && !defined(ZVMATCH_NEON)
static const uint8_t whitespace_keys[4] = {' ', '\t', '\r', '\n'};
#endif

#ifdef __riscv_vector
static inline vuint8m1_t load_table(const uint8_t *table) {
  return __riscv_vle8_v_u8m1(table, 16);
}

static inline vbool8_t lookup_equal(vuint8m1_t bytes, vuint8m1_t table,
                                    vuint8m1_t index, size_t vl) {
  vuint8m1_t candidate = __riscv_vrgather_vv_u8m1(table, index, vl);
  // Equality rejects bytes outside the key set that share a table index.
  return __riscv_vmseq_vv_u8m1_b8(candidate, bytes, vl);
}

static inline vbool8_t lookup_whitespace(vuint8m1_t bytes, vuint8m1_t table,
                                         size_t vl) {
  vuint8m1_t index = __riscv_vand_vx_u8m1(bytes, 15, vl);
  return lookup_equal(bytes, table, index, vl);
}
#endif

#if defined(__riscv_vector) && !defined(__riscv_zvmatch)
static inline vbool8_t lookup_operators(vuint8m1_t bytes, vuint8m1_t table,
                                        size_t vl) {
  vuint8m1_t biased = __riscv_vadd_vx_u8m1(bytes, 3, vl);
  vuint8m1_t index = __riscv_vsrl_vx_u8m1(biased, 4, vl);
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
  vuint8m1_t operator_lookup = load_table(operator_table);
#endif
  vuint8m1_t space_lookup = load_table(whitespace_table);
  size_t vlmax = __riscv_vsetvlmax_e8m1();
  for (size_t i = 0; i < count;) {
    size_t vl = bitmap_vl(count - i, vlmax);
    vuint8m1_t values = __riscv_vle8_v_u8m1(input + i, vl);
#ifdef __riscv_zvmatch
    vbool8_t op = match_u8m1(values, operator_keys, vl);
#else
    vbool8_t op = lookup_operators(values, operator_lookup, vl);
#endif
    vbool8_t ws = lookup_whitespace(values, space_lookup, vl);
    __riscv_vsm_v_b8(operators + i / 8, op, vl);
    __riscv_vsm_v_b8(whitespace + i / 8, ws, vl);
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
