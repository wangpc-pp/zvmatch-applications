#include "json_bitmap.h"
#include "workloads.h"

void simdjson_stage1(const uint8_t *input, size_t count, uint8_t *operators,
                     uint8_t *whitespace) {
#ifdef __riscv_vector
#ifdef __riscv_zvmatch
  zvmatch_u8_keys_t operator_keys = prepare_u8_keys(json_structural_keys, 6);
#else
  vuint8m1_t operator_table = load_operator_table();
#endif
  vuint8m1_t space_table = load_whitespace_table();
  size_t vlmax = __riscv_vsetvlmax_e8m1();
  for (size_t i = 0; i < count;) {
    size_t vl = bitmap_vl(count - i, vlmax);
    vuint8m1_t values = __riscv_vle8_v_u8m1(input + i, vl);
#ifdef __riscv_zvmatch
    vbool8_t op = match_u8m1(values, operator_keys, vl);
#else
    vbool8_t op = lookup_operators(values, operator_table, vl);
#endif
    vbool8_t ws = lookup_whitespace(values, space_table, vl);
    __riscv_vsm_v_b8(operators + i / 8, op, vl);
    __riscv_vsm_v_b8(whitespace + i / 8, ws, vl);
    i += vl;
  }
  clear_bitmap_tail(count, operators, whitespace);
#elif defined(ZVMATCH_SVE2)
  svuint8_t keys = sve_keys_u8(json_structural_keys, 6);
  svuint8_t space_table = svld1rq_u8(svptrue_b8(), json_whitespace_table());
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
  uint8x16_t operator_table = vld1q_u8(json_operator_table());
  uint8x16_t space_table = vld1q_u8(json_whitespace_table());
  for (size_t i = 0; i < count; i += 16) {
    size_t lanes = count - i < 16 ? count - i : 16;
    uint8x16_t values = neon_load_u8(input + i, lanes);
    uint8x16_t op = neon_lookup_operators(values, operator_table);
    uint8x16_t ws = neon_lookup_whitespace(values, space_table);
    neon_store_bitmaps(operators + i / 8, whitespace + i / 8, op, ws, lanes);
  }
#else
  scalar_json_bitmaps(input, count, operators, whitespace, false);
#endif
}
