#include "applications.h"
#include "bench.h"
#include "fixtures.h"

enum { ELEMENTS = APPLICATION_COUNT };

static uint8_t input[ELEMENTS];
static uint8_t output[ELEMENTS];

static void prepare(void) {
  repeat_text(input, ELEMENTS,
              "GET /models HTTP/1.1\r\nHost: example.com\r\n"
              "Accept: text/*; q=1, */*\r\n\r\n");
}

static uint64_t run(void) {
  http_delimiter_mask(input, output, ELEMENTS);
  return 0;
}

const struct benchmark benchmark_http = {
    .name = "http",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .output_kind = BYTES,
    .output.bytes = output,
};
