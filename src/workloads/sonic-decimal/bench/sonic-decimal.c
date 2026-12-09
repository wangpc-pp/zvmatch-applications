#include "bench.h"
#include "workloads.h"

enum { ELEMENTS = 21 };

static uint8_t input[ELEMENTS];
static size_t digits_consumed;

static void prepare(void) {
  repeat_text(input, ELEMENTS, "12345678901234567;xyz");
}

static uint64_t run(size_t count) {
  return sonic_decimal(input, count, &digits_consumed);
}

static uint64_t reference(size_t count) {
  size_t digits = 0;
  uint64_t value = 0;
  while (digits < count && digits < 19 && input[digits] >= '0' &&
         input[digits] <= '9') {
    value = value * 10 + (uint64_t)(input[digits] - '0');
    ++digits;
  }
  digits_consumed = digits;
  return value;
}

const struct benchmark benchmark_sonic_decimal = {
    .name = "sonic-decimal",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
    .output_kind = DECIMAL,
    .output.digits_consumed = &digits_consumed,
};
