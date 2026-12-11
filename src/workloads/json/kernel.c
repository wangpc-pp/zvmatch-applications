#include "classification.h"
#include "keys.h"
#include "workloads.h"

void json_classify(const uint8_t *input, uint8_t *output, size_t count) {
#ifdef __riscv_zvmatch
  zvmatch_u8_keys_t structural_keyset =
      prepare_u8_keys(json_structural_keys, 6);
  zvmatch_u8_keys_t whitespace_keyset =
      prepare_u8_keys(json_whitespace_keys, 4);
  zvmatch_u8_keys_t quote_escape_keyset =
      prepare_u8_keys(json_quote_escape_keys, 2);
  size_t vlmax = rvv_setvlmax_e8();
  rvv_u8_t zero = rvv_move_u8(0, vlmax);
  while (count != 0) {
    size_t vl = rvv_setvl_e8(count);
    rvv_u8_t values = rvv_load_u8(input, vl);
    rvv_mask8_t structural = match_u8query(values, structural_keyset, vl);
    rvv_mask8_t whitespace = match_u8query(values, whitespace_keyset, vl);
    rvv_mask8_t quote_escape = match_u8query(values, quote_escape_keyset, vl);
    rvv_u8_t result =
        materialize_u8(structural, JSON_CLASS_STRUCTURAL, vl, zero);
    rvv_u8_t next = materialize_u8(whitespace, JSON_CLASS_WHITESPACE, vl, zero);
    result = rvv_or_vv_u8(result, next, vl);
    next = materialize_u8(quote_escape, JSON_CLASS_QUOTE_OR_ESCAPE, vl, zero);
    result = rvv_or_vv_u8(result, next, vl);
    rvv_store_u8(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
#elif defined(__riscv_vector)
  while (count != 0) {
    size_t vl = rvv_setvl_e8(count);
    rvv_u8_t values = rvv_load_u8(input, vl);
    rvv_mask8_t structural = match_u8_keys(values, json_structural_keys, 6, vl);
    rvv_mask8_t whitespace = match_u8_keys(values, json_whitespace_keys, 4, vl);
    rvv_mask8_t quote_escape =
        match_u8_keys(values, json_quote_escape_keys, 2, vl);
    rvv_u8_t result = materialize_u8(structural, JSON_CLASS_STRUCTURAL, vl);
    rvv_u8_t next = materialize_u8(whitespace, JSON_CLASS_WHITESPACE, vl);
    result = rvv_or_vv_u8(result, next, vl);
    next = materialize_u8(quote_escape, JSON_CLASS_QUOTE_OR_ESCAPE, vl);
    result = rvv_or_vv_u8(result, next, vl);
    rvv_store_u8(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
#elif defined(ZVMATCH_SVE2)
  svuint8_t structural = sve_keys_u8(json_structural_keys, 6);
  svuint8_t whitespace = sve_keys_u8(json_whitespace_keys, 4);
  svuint8_t quote_escape = sve_keys_u8(json_quote_escape_keys, 2);
  for (size_t i = 0; i < count; i += svcntb()) {
    svbool_t active = svwhilelt_b8(i, count);
    svuint8_t values = svld1_u8(active, input + i);
    svbool_t s = svmatch_u8(active, values, structural);
    svbool_t w = svmatch_u8(active, values, whitespace);
    svbool_t q = svmatch_u8(active, values, quote_escape);
    svuint8_t flags = svorr_u8_x(active, svdup_n_u8_z(s, JSON_CLASS_STRUCTURAL),
                                 svdup_n_u8_z(w, JSON_CLASS_WHITESPACE));
    flags =
        svorr_u8_x(active, flags, svdup_n_u8_z(q, JSON_CLASS_QUOTE_OR_ESCAPE));
    svst1_u8(active, output + i, flags);
  }
#elif defined(ZVMATCH_NEON)
  for (size_t i = 0; i < count;) {
    size_t lanes = count - i < 16 ? count - i : 16;
    uint8x16_t values = neon_load_u8(input + i, lanes);
    uint8x16_t s = neon_match_u8(values, json_structural_keys, 6);
    uint8x16_t w = neon_match_u8(values, json_whitespace_keys, 4);
    uint8x16_t q = neon_match_u8(values, json_quote_escape_keys, 2);
    uint8x16_t flags = vorrq_u8(vandq_u8(s, vdupq_n_u8(JSON_CLASS_STRUCTURAL)),
                                vandq_u8(w, vdupq_n_u8(JSON_CLASS_WHITESPACE)));
    flags =
        vorrq_u8(flags, vandq_u8(q, vdupq_n_u8(JSON_CLASS_QUOTE_OR_ESCAPE)));
    if (lanes == 16) {
      vst1q_u8(output + i, flags);
    } else {
      uint8_t tail[16];
      vst1q_u8(tail, flags);
      memcpy(output + i, tail, lanes);
    }
    i += lanes;
  }
#else
  for (size_t index = 0; index != count; ++index) {
    uint8_t value = input[index];
    output[index] =
        (contains_u8(value, json_structural_keys, 6) ? JSON_CLASS_STRUCTURAL
                                                     : 0) |
        (contains_u8(value, json_whitespace_keys, 4) ? JSON_CLASS_WHITESPACE
                                                     : 0) |
        (contains_u8(value, json_quote_escape_keys, 2)
             ? JSON_CLASS_QUOTE_OR_ESCAPE
             : 0);
  }
#endif
}
