#include "bitmap.h"
#include "workloads.h"

#if defined(__riscv_zvmatch) || defined(ZVMATCH_SVE2) ||                       \
    (!defined(__riscv_vector) && !defined(ZVMATCH_NEON))
static const uint8_t structural_keys[8] = {'{', '}', '[', ']',
                                           ',', ':', '{', '{'};
static const uint8_t whitespace_keys[4] = {' ', '\t', '\r', '\n'};
#endif

#if (defined(__riscv_vector) && !defined(__riscv_zvmatch)) ||                  \
    defined(ZVMATCH_NEON)
// Class bits 0 through 4 are brackets/braces, comma, colon, TAB/LF/CR
// and space. A byte belongs only if both nibbles carry that class bit.
static const uint8_t lemire_low[16] = {
    16, 0, 0, 0, 0, 0, 0, 0, 0, 8, 12, 1, 2, 9, 0, 0,
};
static const uint8_t lemire_high[16] = {
    8, 0, 18, 4, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
};
#endif

void lemire_classifier(const uint8_t *input, size_t count, uint8_t *operators,
                       uint8_t *whitespace) {
#ifdef __riscv_vector
#ifdef __riscv_zvmatch
  zvmatch_u8_keys_t operator_keys = prepare_u8_keys(structural_keys, 6);
  zvmatch_u8_keys_t space_keys = prepare_u8_keys(whitespace_keys, 4);
#else
  vuint8m1_t low = __riscv_vle8_v_u8m1(lemire_low, 16);
  vuint8m1_t high = __riscv_vle8_v_u8m1(lemire_high, 16);
#endif
  size_t vlmax = __riscv_vsetvlmax_e8m1();
  for (size_t i = 0; i < count;) {
    size_t vl = bitmap_vl(count - i, vlmax);
    vuint8m1_t values = __riscv_vle8_v_u8m1(input + i, vl);
#ifdef __riscv_zvmatch
    vbool8_t op = match_u8m1(values, operator_keys, vl);
    vbool8_t ws = match_u8m1(values, space_keys, vl);
#else
    vuint8m1_t lo_index = __riscv_vand_vx_u8m1(values, 15, vl);
    vuint8m1_t hi_index = __riscv_vsrl_vx_u8m1(values, 4, vl);
    vuint8m1_t lo = __riscv_vrgather_vv_u8m1(low, lo_index, vl);
    vuint8m1_t hi = __riscv_vrgather_vv_u8m1(high, hi_index, vl);
    vuint8m1_t classes = __riscv_vand_vv_u8m1(lo, hi, vl);
    vuint8m1_t op_bits = __riscv_vand_vx_u8m1(classes, 7, vl);
    vbool8_t op = __riscv_vmsne_vx_u8m1_b8(op_bits, 0, vl);
    vbool8_t ws = __riscv_vmsgtu_vx_u8m1_b8(classes, 7, vl);
#endif
    __riscv_vsm_v_b8(operators + i / 8, op, vl);
    __riscv_vsm_v_b8(whitespace + i / 8, ws, vl);
    i += vl;
  }
  clear_bitmap_tail(count, operators, whitespace);
#elif defined(ZVMATCH_SVE2)
  sve_bitmaps(input, count, operators, whitespace, structural_keys, 6,
              whitespace_keys, 4);
#elif defined(ZVMATCH_NEON)
  uint8x16_t low = vld1q_u8(lemire_low);
  uint8x16_t high = vld1q_u8(lemire_high);
  for (size_t i = 0; i < count; i += 16) {
    size_t lanes = count - i < 16 ? count - i : 16;
    uint8x16_t values = neon_load_u8(input + i, lanes);
    uint8x16_t lo = vqtbl1q_u8(low, vandq_u8(values, vdupq_n_u8(15)));
    uint8x16_t hi = vqtbl1q_u8(high, vshrq_n_u8(values, 4));
    uint8x16_t classes = vandq_u8(lo, hi);
    uint8x16_t op = vtstq_u8(classes, vdupq_n_u8(7));
    uint8x16_t ws = vcgtq_u8(classes, vdupq_n_u8(7));
    neon_store_bitmaps(operators + i / 8, whitespace + i / 8, op, ws, lanes);
  }
#else
  scalar_bitmaps(input, count, operators, whitespace, structural_keys, 6,
                 whitespace_keys, 4);
#endif
}
