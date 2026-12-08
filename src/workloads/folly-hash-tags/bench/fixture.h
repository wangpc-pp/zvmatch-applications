#ifndef ZVMATCH_FOLLY_HASH_TAGS_FIXTURE_H
#define ZVMATCH_FOLLY_HASH_TAGS_FIXTURE_H

#include "fixtures.h"

static inline void fill_tags(uint8_t *tags, size_t count) {
  for (size_t i = 0; i < count; ++i)
    tags[i] = 1 + i;
  tags[count] = 0x5d; // An inactive lane also has this tag.
}

#endif
