#include "bench.h"
#include "fixtures.h"
#include "workloads.h"

enum { ELEMENTS = 21 };

static uint8_t input[ELEMENTS];
static size_t digits_consumed;

static void prepare(void) {
  repeat_text(input, ELEMENTS, "12345678901234567;xyz");
}

static uint64_t run(void) {
  return sonic_decimal(input, ELEMENTS, &digits_consumed);
}

const struct benchmark benchmark_sonic_decimal = {
    .name = "sonic-decimal",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .output_kind = DECIMAL,
    .output.digits_consumed = &digits_consumed,
};
