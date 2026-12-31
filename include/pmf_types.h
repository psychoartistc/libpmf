#ifndef PMF_TYPES_H_
#define PMF_TYPES_H_

#include "pmf_platform.h"

#define PMF_ENOMEM 1
#define PMF_EINVAL 2

#define PMF_MAX_ORDER 10
#define PMF_CACHE_ALIGN 64
#define PMF_NIL_IDX 0xFFFFFFFF /* UINT32_MAX */

struct pmf_order_level {
  pmf_u64 head;

  pmf_u32 *next;
  pmf_u64 *free_bmp;

  pmf_u64 block_count;

  pmf_u8 _pad[PMF_CACHE_ALIGN - 32];
};

#endif
