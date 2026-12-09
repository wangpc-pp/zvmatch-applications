#include "../keys.h"
#include "bench.h"
#include "workloads.h"

enum { ELEMENTS = STANDARD_COUNT };

static uint8_t input[ELEMENTS];
static uint8_t output[ELEMENTS];

static void prepare(void) {
  repeat_text(input, ELEMENTS,
              "GET /models HTTP/1.1\r\nHost: example.com\r\n"
              "Accept: text/*; q=1, */*\r\n\r\n");
}

static uint64_t run(size_t count) {
  http_delimiter_mask(input, output, count);
  return 0;
}

static uint64_t reference(size_t count) {
  for (size_t i = 0; i < count; ++i)
    output[i] = contains_u8(input[i], http_delimiter_keys, 8);
  return 0;
}

const struct benchmark benchmark_http = {
    .name = "http",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
    .output_kind = BYTES,
    .output.bytes = output,
};
