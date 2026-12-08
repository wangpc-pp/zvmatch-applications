#include "json_bitmap.h"
#include "workloads.h"

void kunpeng_string_masks(const uint8_t *input, size_t count, uint8_t *quotes,
                          uint8_t *backslashes) {
#ifdef __riscv_vector
#if defined(ZVMATCH_VS_ONLY) || defined(ZVMATCH_VX_ONLY)
  zvmatch_u8_keys_t quote_keys = prepare_u8_keys(json_quote_escape_keys, 1);
  zvmatch_u8_keys_t backslash_keys =
      prepare_u8_keys(json_quote_escape_keys + 1, 1);
#endif
  size_t vlmax = __riscv_vsetvlmax_e8m1();
  for (size_t i = 0; i < count;) {
    size_t vl = bitmap_vl(count - i, vlmax);
    vuint8m1_t values = __riscv_vle8_v_u8m1(input + i, vl);
#if defined(ZVMATCH_VS_ONLY) || defined(ZVMATCH_VX_ONLY)
    vbool8_t quote = match_u8m1(values, quote_keys, vl);
    vbool8_t backslash = match_u8m1(values, backslash_keys, vl);
#else
    vbool8_t quote = __riscv_vmseq_vx_u8m1_b8(values, '"', vl);
    vbool8_t backslash = __riscv_vmseq_vx_u8m1_b8(values, '\\', vl);
#endif
    __riscv_vsm_v_b8(quotes + i / 8, quote, vl);
    __riscv_vsm_v_b8(backslashes + i / 8, backslash, vl);
    i += vl;
  }
  clear_bitmap_tail(count, quotes, backslashes);
#else
  scalar_json_bitmaps(input, count, quotes, backslashes, true);
#endif
}
