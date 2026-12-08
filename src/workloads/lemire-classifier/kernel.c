#include "json_bitmap.h"
#include "workloads.h"

#if defined(__riscv_vector) && !defined(__riscv_zvmatch)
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
  zvmatch_u8_keys_t operator_keys = prepare_u8_keys(json_structural_keys, 6);
  zvmatch_u8_keys_t space_keys = prepare_u8_keys(json_whitespace_keys, 4);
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
#else
  scalar_json_bitmaps(input, count, operators, whitespace, false);
#endif
}
