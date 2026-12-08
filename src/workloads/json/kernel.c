#include "classification.h"
#include "workloads.h"

const uint8_t json_structural_keys[8] = {'{', '}', '[', ']',
                                         ',', ':', '{', '{'};

const uint8_t json_whitespace_keys[8] = {' ', '\t', '\r', '\n',
                                         ' ', ' ',  ' ',  ' '};

const uint8_t json_quote_escape_keys[8] = {'"', '\\', '"', '"',
                                           '"', '"',  '"', '"'};

void json_classify(const uint8_t *input, uint8_t *output, size_t count) {
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
  uintptr_t structural_keys = pack_u8('{', '}', '[', ']', ',', ':', '{', '{');
  uintptr_t whitespace_keys =
      pack_u8(' ', '\t', '\r', '\n', ' ', ' ', ' ', ' ');
  uintptr_t quote_escape_keys =
      pack_u8('"', '\\', '"', '"', '"', '"', '"', '"');
#else
  zvmatch_u8_keys_t structural_keys = prepare_u8_keys(json_structural_keys, 6);
  zvmatch_u8_keys_t whitespace_keys = prepare_u8_keys(json_whitespace_keys, 4);
  zvmatch_u8_keys_t quote_escape_keys =
      prepare_u8_keys(json_quote_escape_keys, 2);
#endif
  size_t vlmax = __riscv_vsetvlmax_e8m4();
  vuint8m4_t zero = __riscv_vmv_v_x_u8m4(0, vlmax);
  while (count != 0) {
    size_t vl = __riscv_vsetvl_e8m4(count);
    vuint8m4_t values = __riscv_vle8_v_u8m4(input, vl);
    vbool2_t structural = match_u8m4(values, structural_keys, vl);
    vbool2_t whitespace = match_u8m4(values, whitespace_keys, vl);
    vbool2_t quote_escape = match_u8m4(values, quote_escape_keys, vl);
    vuint8m4_t result =
        materialize_u8(structural, JSON_CLASS_STRUCTURAL, vl, zero);
    vuint8m4_t next =
        materialize_u8(whitespace, JSON_CLASS_WHITESPACE, vl, zero);
    result = __riscv_vor_vv_u8m4(result, next, vl);
    next = materialize_u8(quote_escape, JSON_CLASS_QUOTE_OR_ESCAPE, vl, zero);
    result = __riscv_vor_vv_u8m4(result, next, vl);
    __riscv_vse8_v_u8m4(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
#elif defined(__riscv_vector)
  while (count != 0) {
    size_t vl = __riscv_vsetvl_e8m4(count);
    vuint8m4_t values = __riscv_vle8_v_u8m4(input, vl);
    vbool2_t structural = match_u8_keys(values, json_structural_keys, 6, vl);
    vbool2_t whitespace = match_u8_keys(values, json_whitespace_keys, 4, vl);
    vbool2_t quote_escape =
        match_u8_keys(values, json_quote_escape_keys, 2, vl);
    vuint8m4_t result = materialize_u8(structural, JSON_CLASS_STRUCTURAL, vl);
    vuint8m4_t next = materialize_u8(whitespace, JSON_CLASS_WHITESPACE, vl);
    result = __riscv_vor_vv_u8m4(result, next, vl);
    next = materialize_u8(quote_escape, JSON_CLASS_QUOTE_OR_ESCAPE, vl);
    result = __riscv_vor_vv_u8m4(result, next, vl);
    __riscv_vse8_v_u8m4(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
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
