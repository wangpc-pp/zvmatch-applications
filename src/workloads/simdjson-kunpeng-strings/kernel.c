#include "bitmap.h"
#include "workloads.h"

#if defined(ZVMATCH_VS_ONLY) || defined(ZVMATCH_VX_ONLY) ||                    \
    (!defined(__riscv_vector) && !defined(ZVMATCH_SVE2) &&                     \
     !defined(ZVMATCH_NEON))
static const uint8_t quote_escape_keys[2] = {'"', '\\'};
#endif

void kunpeng_string_masks(const uint8_t *input, size_t count, uint8_t *quotes,
                          uint8_t *backslashes) {
#ifdef __riscv_vector
#if defined(ZVMATCH_VS_ONLY) || defined(ZVMATCH_VX_ONLY)
  zvmatch_u8_keys_t quote_keys = prepare_u8_keys(quote_escape_keys, 1);
  zvmatch_u8_keys_t backslash_keys = prepare_u8_keys(quote_escape_keys + 1, 1);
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
#elif defined(ZVMATCH_SVE2)
  size_t vl = svcntb();
  for (size_t i = 0; i < count; i += vl) {
    size_t lanes = count - i < vl ? count - i : vl;
    svbool_t active = svwhilelt_b8(i, count);
    svuint8_t values = svld1_u8(active, input + i);
    svbool_t quote = svcmpeq_n_u8(active, values, '"');
    svbool_t backslash = svcmpeq_n_u8(active, values, '\\');
    sve_store_bitmap(quotes + i / 8, quote, lanes);
    sve_store_bitmap(backslashes + i / 8, backslash, lanes);
  }
#elif defined(ZVMATCH_NEON)
  for (size_t i = 0; i < count; i += 16) {
    size_t lanes = count - i < 16 ? count - i : 16;
    uint8x16_t values = neon_load_u8(input + i, lanes);
    uint8x16_t quote = vceqq_u8(values, vdupq_n_u8('"'));
    uint8x16_t backslash = vceqq_u8(values, vdupq_n_u8('\\'));
    neon_store_bitmaps(quotes + i / 8, backslashes + i / 8, quote, backslash,
                       lanes);
  }
#else
  scalar_bitmaps(input, count, quotes, backslashes, quote_escape_keys, 1,
                 quote_escape_keys + 1, 1);
#endif
}
