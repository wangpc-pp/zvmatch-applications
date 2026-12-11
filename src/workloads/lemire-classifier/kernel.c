#include "bitmap.h"
#include "keys.h"
#include "workloads.h"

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
  rvv_u8_t low = rvv_load_u8(lemire_low, 16);
  rvv_u8_t high = rvv_load_u8(lemire_high, 16);
#endif
  size_t vlmax = rvv_setvlmax_e8();
  for (size_t i = 0; i < count;) {
    size_t vl = bitmap_vl(count - i, vlmax);
    rvv_u8_t values = rvv_load_u8(input + i, vl);
#ifdef __riscv_zvmatch
    rvv_mask8_t op = match_u8query(values, operator_keys, vl);
    rvv_mask8_t ws = match_u8query(values, space_keys, vl);
#else
    rvv_u8_t lo_index = rvv_and_vx_u8(values, 15, vl);
    rvv_u8_t hi_index = rvv_srl_vx_u8(values, 4, vl);
    rvv_u8_t lo = rvv_gather_u8(low, lo_index, vl);
    rvv_u8_t hi = rvv_gather_u8(high, hi_index, vl);
    rvv_u8_t classes = rvv_and_vv_u8(lo, hi, vl);
    rvv_u8_t op_bits = rvv_and_vx_u8(classes, 7, vl);
    rvv_mask8_t op = rvv_cmpne_vx_u8(op_bits, 0, vl);
    rvv_mask8_t ws = rvv_cmpgtu_vx_u8(classes, 7, vl);
#endif
    rvv_mask_store8(operators + i / 8, op, vl);
    rvv_mask_store8(whitespace + i / 8, ws, vl);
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
