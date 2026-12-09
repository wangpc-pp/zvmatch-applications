#include "classification.h"
#include "keys.h"
#include "workloads.h"

void http_delimiter_mask(const uint8_t *input, uint8_t *output, size_t count) {
  classify_u8(input, output, count, http_delimiter_keys, 8);
}
