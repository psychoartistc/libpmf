#ifndef PMF_BITMAP_H_
#define PMF_BITMAP_H_

#include "pmf_types.h"

int pmf_bitmap_cas_bit(struct pmf_order_level *lvl, pmf_u32 idx, int expected,
                       int desired);
int pmf_bitmap_try_set(struct pmf_order_level *lvl, pmf_u32 idx);
int pmf_bitmap_try_clear(struct pmf_order_level *lvl, pmf_u32 idx);

#endif
