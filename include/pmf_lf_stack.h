#ifndef PMF_LF_STACK_H_
#define PMF_LF_STACK_H_

#include "pmf_utils.h"

/* lock free stack that holds u32 indexes */

/* TODO: use bit struct */
static inline pmf_u64 pmf_pack_head(pmf_u32 idx, pmf_u32 tag) {
  return ((pmf_u64)tag << 32) | idx;
}

static inline pmf_u32 pmf_head_idx(pmf_u64 head) {
  return (pmf_u32)(head & UINT32_MAX);
}

static inline pmf_u32 pmf_head_tag(pmf_u64 head) {
  return (pmf_u32)(head >> 32);
}

#endif
