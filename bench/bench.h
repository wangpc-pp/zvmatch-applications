#ifndef ZVMATCH_BENCH_H
#define ZVMATCH_BENCH_H

#include <stddef.h>
#include <stdint.h>

enum { APPLICATION_COUNT = 4099 };

enum output_kind { VALUE, DECIMAL, BYTES, HALFWORDS, BITMAPS };

struct benchmark {
  const char *name;
  size_t count;
  void (*prepare)(void);
  uint64_t (*run)(void);
  enum output_kind output_kind;
  union {
    const size_t *digits_consumed;
    const uint8_t *bytes;
    const uint16_t *halfwords;
    struct {
      const uint8_t *first;
      const uint8_t *second;
    } bitmaps;
  } output;
};

#endif
