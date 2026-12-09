#include "keys.h"
#include "search_bytes.h"
#include "workloads.h"

size_t json_find_quote_or_escape(const uint8_t *input, size_t count) {
  return search_u8(input, count, quote_escape_keys, 2, FIRST_OF_TWO);
}
