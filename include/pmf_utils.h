#ifndef PMF_UTILS_H_
#define PMF_UTILS_H_

#include "pmf_types.h"

static inline pmf_u64 pmf_div_ceil(pmf_u64 x, pmf_u64 y) {
  return x / y + (x % y != 0);
}

static inline pmf_u64 pmf_align_up(pmf_u64 x, pmf_u64 align) {
  return pmf_div_ceil(x, align) * align;
}

static inline pmf_u64 pmf_order_for_count(pmf_u64 count) {
  pmf_u64 order = 0;
  pmf_u64 size = 1;

  while (size < count && order <= PMF_MAX_ORDER) {
    /* first time using this operator!... */
    /* kinda nervous >~< */
    size <<= 1;
    ++order;
  }

  return order;
}

#endif
