#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "bench.h"
#include "workloads.h"

enum { ELEMENTS_PER_BATCH = 1024 * 1024 };

#define ARRAY_SIZE(array) (sizeof(array) / sizeof((array)[0]))

// Counts around every vector, key-group, and bitmap byte boundary.
static const size_t short_counts[] = {
    0,  1,  3,  7,   8,   9,   15,  16,  17,  31,  32,  33,
    63, 64, 65, 127, 128, 129, 255, 256, 257, 511, 512, 513,
};

#define BENCHMARK_CASES(CASE)                                                  \
  CASE(tokenizer_ascii)                                                        \
  CASE(tokenizer_unicode)                                                      \
  CASE(tokenizer_split_ascii)                                                  \
  CASE(tokenizer_split_chinese)                                                \
  CASE(tokenizer_split_mixed)                                                  \
  CASE(csv)                                                                    \
  CASE(json)                                                                   \
  CASE(http)                                                                   \
  CASE(database_in)                                                            \
  CASE(image_palette)                                                          \
  CASE(network_ports)                                                          \
  CASE(sonic_whitespace)                                                       \
  CASE(sonic_decimal)                                                          \
  CASE(simdjson_stage1)                                                        \
  CASE(simdjson_kunpeng_classifier)                                            \
  CASE(simdjson_kunpeng_strings)                                               \
  CASE(lemire_classifier)                                                      \
  CASE(stl_first_of_4x14)                                                      \
  CASE(stl_first_of_4x204)                                                     \
  CASE(stl_first_of_7x6112)                                                    \
  CASE(stl_first_of_11x2022)                                                   \
  CASE(stl_first_of_u16)                                                       \
  CASE(folly_first_of)                                                         \
  CASE(folly_first_not_of)                                                     \
  CASE(folly_chm_tag_miss)                                                     \
  CASE(folly_f14_tag_miss)                                                     \
  CASE(folly_f14_candidate)                                                    \
  CASE(simsimd_128x128)                                                        \
  CASE(simsimd_128x1024)                                                       \
  CASE(simsimd_1024x1024)                                                      \
  CASE(simsimd_1024x8192)                                                      \
  CASE(simsimd_partial_block)                                                  \
  CASE(arm_any_miss)                                                           \
  CASE(arm_any_1pct)

#define DECLARE_CASE(name) extern const struct benchmark benchmark_##name;
BENCHMARK_CASES(DECLARE_CASE)
#undef DECLARE_CASE

static const struct benchmark *const benchmarks[] = {
#define ADD_CASE(name) &benchmark_##name,
    BENCHMARK_CASES(ADD_CASE)
#undef ADD_CASE
};
#undef BENCHMARK_CASES

void repeat_text(uint8_t *input, size_t count, const char *sample) {
  size_t length = strlen(sample);
  for (size_t i = 0; i < count;) {
    size_t chunk = count - i < length ? count - i : length;
    memcpy(input + i, sample, chunk);
    i += chunk;
  }
}

void fill_json(uint8_t *input, size_t count) {
  repeat_text(input, count,
              "{\n\t\"keys\": [8, 16], \"value\": \"quote: \\\"\"}\r\n");
}

void fill_halfwords(uint16_t *input, size_t count, const uint16_t *keys,
                    size_t key_count) {
  uint32_t random = UINT32_C(0x13579bdf);
  for (size_t i = 0; i < count; ++i)
    input[i] = i % 17 == 0 ? keys[i / 17 % key_count] : next_random(&random);
}

size_t ref_first_u8(const uint8_t *input, size_t count, const uint8_t *keys,
                    size_t key_count, bool match) {
  for (size_t i = 0; i < count; ++i)
    if ((contains_u8(input[i], keys, key_count) != 0) == match)
      return i;
  return count;
}

size_t ref_first_u16(const uint16_t *input, size_t count, const uint16_t *keys,
                     size_t key_count, bool match) {
  for (size_t i = 0; i < count; ++i)
    if ((contains_u16(input[i], keys, key_count) != 0) == match)
      return i;
  return count;
}

void ref_bitmaps(const uint8_t *input, size_t count, uint8_t *first,
                 uint8_t *second, const uint8_t *first_keys,
                 size_t first_key_count, const uint8_t *second_keys,
                 size_t second_key_count) {
  size_t bytes = (count + 7) / 8;
  memset(first, 0, bytes);
  memset(second, 0, bytes);
  for (size_t i = 0; i < count; ++i) {
    first[i / 8] |= (unsigned)contains_u8(input[i], first_keys, first_key_count)
                    << (i % 8);
    second[i / 8] |=
        (unsigned)contains_u8(input[i], second_keys, second_key_count)
        << (i % 8);
  }
}

// Both inputs are sorted, unique sets.
size_t ref_intersection(const uint16_t *a, size_t a_count, const uint16_t *b,
                        size_t b_count) {
  size_t common = 0;
  size_t i = 0;
  size_t j = 0;
  while (i < a_count && j < b_count) {
    if (a[i] < b[j]) {
      ++i;
    } else if (b[j] < a[i]) {
      ++j;
    } else {
      ++common;
      ++i;
      ++j;
    }
  }
  return common;
}

static uint64_t hash_element(uint64_t hash, uint64_t value) {
  return (hash ^ value) * UINT64_C(1099511628211);
}

static uint64_t output_digest(const struct benchmark *b) {
  uint64_t hash = UINT64_C(1469598103934665603);
  switch (b->output_kind) {
  case VALUE:
    break;
  case DECIMAL:
    return hash_element(hash, *b->output.digits_consumed);
  case BYTES:
    for (size_t i = 0; i < b->count; ++i)
      hash = hash_element(hash, b->output.bytes[i]);
    break;
  case HALFWORDS:
    for (size_t i = 0; i < b->count; ++i)
      hash = hash_element(hash, b->output.halfwords[i]);
    break;
  case BITMAPS:
    for (size_t i = 0; i < (b->count + 7) / 8; ++i) {
      hash = hash_element(hash, b->output.bitmaps.first[i]);
      hash = hash_element(hash, b->output.bitmaps.second[i]);
    }
    break;
  }
  return hash;
}

static uint64_t result_digest(const struct benchmark *b, uint64_t result) {
  return b->output_kind == VALUE ? result
                                 : hash_element(output_digest(b), result);
}

// Mark every output byte so that writes beyond count are detected.
static void mark_output(const struct benchmark *b) {
  switch (b->output_kind) {
  case VALUE:
  case DECIMAL:
    break;
  case BYTES:
    memset(b->output.bytes, 0xa5, b->count);
    break;
  case HALFWORDS:
    memset(b->output.halfwords, 0xa5, b->count * sizeof(uint16_t));
    break;
  case BITMAPS:
    memset(b->output.bitmaps.first, 0xa5, (b->count + 7) / 8);
    memset(b->output.bitmaps.second, 0xa5, (b->count + 7) / 8);
    break;
  }
}

static int check_length(const struct benchmark *b, size_t count) {
  mark_output(b);
  uint64_t actual = b->run(count);
  uint64_t actual_output = output_digest(b);
  mark_output(b);
  uint64_t expected = b->reference(count);
  uint64_t expected_output = output_digest(b);
  if (actual != expected || actual_output != expected_output) {
    fprintf(stderr,
            "%s mismatch at count=%zu: result=%" PRIu64 " expected=%" PRIu64
            " output=%016" PRIx64 " expected=%016" PRIx64 "\n",
            b->name, count, actual, expected, actual_output, expected_output);
    return 1;
  }
  return 0;
}

static int check(const struct benchmark *b) {
  size_t lengths = 0;
  size_t previous = SIZE_MAX;
  for (size_t i = 0; i <= ARRAY_SIZE(short_counts); ++i) {
    size_t count = i < ARRAY_SIZE(short_counts) ? short_counts[i] : b->count;
    if (count > b->count)
      count = b->count;
    if (count == previous)
      continue;
    previous = count;
    if (check_length(b, count) != 0)
      return 1;
    ++lengths;
  }
  printf("%-29s PASS, %zu input lengths\n", b->name, lengths);
  return 0;
}

static int measure(const struct benchmark *b, size_t iterations) {
  if (iterations == 0) {
    iterations = ELEMENTS_PER_BATCH / b->count;
    if (iterations < 4)
      iterations = 4;
  }
  b->prepare();
  b->run(b->count);
  struct timespec start, end;
  if (clock_gettime(CLOCK_MONOTONIC, &start) != 0) {
    perror("clock_gettime");
    return 1;
  }
  uint64_t result = 0;
  for (size_t i = 0; i < iterations; ++i)
    result = b->run(b->count);
  if (clock_gettime(CLOCK_MONOTONIC, &end) != 0) {
    perror("clock_gettime");
    return 1;
  }
  double ns = (end.tv_sec - start.tv_sec) * 1e9 + end.tv_nsec - start.tv_nsec;
  printf("%-29s %8zu %10zu %14.2f %016" PRIx64 "\n", b->name, b->count,
         iterations, ns / iterations, result_digest(b, result));
  return 0;
}

int main(int argc, char **argv) {
  size_t count = sizeof(benchmarks) / sizeof(benchmarks[0]);
  if (argc == 2 && strcmp(argv[1], "--list") == 0) {
    for (size_t i = 0; i < count; ++i)
      puts(benchmarks[i]->name);
    return 0;
  }
  if (argc == 2 && strcmp(argv[1], "--check") == 0) {
    printf("Running %s checks\n", implementation_name());
    for (size_t i = 0; i < count; ++i) {
      benchmarks[i]->prepare();
      if (check(benchmarks[i]) != 0)
        return 1;
    }
    puts("All checks passed");
    return 0;
  }
  if (argc > 3) {
    fprintf(stderr, "usage: %s [--list | --check | WORKLOAD [ITERATIONS]]\n",
            argv[0]);
    return 2;
  }
  const char *name = argc > 1 ? argv[1] : "all";
  size_t iterations = 0;
  if (argc == 3) {
    char *end;
    errno = 0;
    uintmax_t value = strtoumax(argv[2], &end, 10);
    if (argv[2][0] < '0' || argv[2][0] > '9' || *end || errno || value == 0 ||
        value > SIZE_MAX) {
      fprintf(stderr, "invalid iteration count: %s\n", argv[2]);
      return 2;
    }
    iterations = (size_t)value;
  }

  bool all = strcmp(name, "all") == 0;
  bool found = false;
  for (size_t i = 0; i < count; ++i) {
    const struct benchmark *b = benchmarks[i];
    if (!all && strcmp(name, b->name) != 0)
      continue;
    if (!found) {
      printf("%s\n", implementation_name());
      printf("%-29s %8s %10s %14s %16s\n", "workload", "elements", "iterations",
             "ns/call", "result");
      found = true;
    }
    if (measure(b, iterations) != 0)
      return 1;
  }
  if (!found) {
    fprintf(stderr, "unknown workload: %s (use --list)\n", name);
    return 2;
  }
  return 0;
}
