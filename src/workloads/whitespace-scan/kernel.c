#include "search_bytes.h"
#include "workloads.h"

size_t json_skip_whitespace(const uint8_t *input, size_t count) {
  return search_u8(input, count, json_whitespace_keys, 4, FIRST_NOT_OF);
}
