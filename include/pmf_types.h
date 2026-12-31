#ifndef PMF_TYPES_H_
#define PMF_TYPES_H_

#include "pmf_platform.h"

#define PMF_ENOMEM 1
#define PMF_EINVAL 2
#define PMF_EOFLOW 3
#define PMF_DBFREE 4
#define PMF_BADORD 5

#define PMF_MAX_ORDER 10
#define PMF_CACHE_ALIGN 64
#define PMF_NIL_IDX 0xFFFFFFFF /* UINT32_MAX */
#define PMF_PAGE_SIZE 4096

struct pmf_mmap_entry {
  pmf_u64 base;
  pmf_u64 length;
  pmf_u8 type;
};

struct pmf_mmap {
  struct pmf_mmap_entry **entries;
  pmf_u64 entries_count;
};

struct pmf_order_level {
  PMF_ATOMIC(pmf_u64) head;

  PMF_ATOMIC(pmf_u32) * next;
  PMF_ATOMIC(pmf_u64) * free_bmp;

  pmf_u64 block_count;

  pmf_u8 _pad[PMF_CACHE_ALIGN - 32];
};

struct pmf_allocator {
  pmf_alignas(PMF_CACHE_ALIGN) struct pmf_order_level levels[PMF_MAX_ORDER + 1];
  PMF_ATOMIC(pmf_u64) frame_count;
};

struct pmf_alloc_result {
  pmf_u64 phys;
  pmf_i32 error;
  pmf_u8 ok;
};

#endif
