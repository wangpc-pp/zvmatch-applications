#include "search_bytes.h"
#include "workloads.h"

bool arm_any_of_u8(const uint8_t *input, size_t count, const uint8_t keys[16]) {
  return search_u8(input, count, keys, 8, ANY_OF) != count;
}
