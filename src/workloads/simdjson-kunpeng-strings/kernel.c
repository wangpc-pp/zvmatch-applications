#include "bitmap.h"
#include "keys.h"
#include "workloads.h"

void kunpeng_string_masks(const uint8_t *input, size_t count, uint8_t *quotes,
                          uint8_t *backslashes) {
#ifdef __riscv_vector
#ifdef __riscv_zvmatch
  zvmatch_u8_keys_t quote_key = prepare_u8_keys(quote_keys, 1);
  zvmatch_u8_keys_t backslash_key = prepare_u8_keys(backslash_keys, 1);
#endif
  size_t vlmax = rvv_setvlmax_e8();
  for (size_t i = 0; i < count;) {
    size_t vl = bitmap_vl(count - i, vlmax);
    rvv_u8_t values = rvv_load_u8(input + i, vl);
#ifdef __riscv_zvmatch
    rvv_mask8_t quote = match_u8query(values, quote_key, vl);
    rvv_mask8_t backslash = match_u8query(values, backslash_key, vl);
#else
    rvv_mask8_t quote = rvv_cmpeq_vx_u8(values, '"', vl);
    rvv_mask8_t backslash = rvv_cmpeq_vx_u8(values, '\\', vl);
#endif
    rvv_mask_store8(quotes + i / 8, quote, vl);
    rvv_mask_store8(backslashes + i / 8, backslash, vl);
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
  scalar_bitmaps(input, count, quotes, backslashes, quote_keys, 1,
                 backslash_keys, 1);
#endif
}
