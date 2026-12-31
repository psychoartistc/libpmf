#ifndef PMF_LF_STACK_H_
#define PMF_LF_STACK_H_

#include "pmf_types.h"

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

int pmf_lf_stack_pop(struct pmf_order_level *lvl, pmf_u32 *out);
int pmf_lf_stack_push(struct pmf_order_level *lvl, pmf_u32 idx);

#endif
