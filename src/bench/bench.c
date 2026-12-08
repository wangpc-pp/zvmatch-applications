#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "applications.h"
#include "bench.h"

enum { ELEMENTS_PER_BATCH = 1024 * 1024 };

#define BENCHMARK_CASE(name) extern const struct benchmark benchmark_##name;
#include "cases.def"
#undef BENCHMARK_CASE

static const struct benchmark *const benchmarks[] = {
#define BENCHMARK_CASE(name) &benchmark_##name,
#include "cases.def"
#undef BENCHMARK_CASE
};

static uint64_t hash_element(uint64_t hash, uint64_t value) {
  return (hash ^ value) * UINT64_C(1099511628211);
}

static uint64_t result_digest(const struct benchmark *b, uint64_t result) {
  uint64_t hash = UINT64_C(1469598103934665603);
  switch (b->output_kind) {
  case VALUE:
    return result;
  case DECIMAL:
    return hash_element(result, *b->output.digits_consumed);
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

static int measure(const struct benchmark *b, size_t iterations) {
  if (iterations == 0) {
    iterations = ELEMENTS_PER_BATCH / b->count;
    if (iterations < 4)
      iterations = 4;
  }
  b->prepare();
  b->run();
  struct timespec start, end;
  if (clock_gettime(CLOCK_MONOTONIC, &start) != 0) {
    perror("clock_gettime");
    return 1;
  }
  uint64_t result = 0;
  for (size_t i = 0; i < iterations; ++i)
    result = b->run();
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
  if (argc > 3) {
    fprintf(stderr, "usage: %s [--list | WORKLOAD [ITERATIONS]]\n", argv[0]);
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
