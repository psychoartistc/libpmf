#ifndef PMF_ALLOCATE_H_
#define PMF_ALLOCATE_H_

#include "pmf_types.h"

struct pmf_metadata {
  struct pmf_mmap_entry *entry;
  pmf_u64 base;
  pmf_u64 length;
  pmf_i32 error;
  pmf_u8 ok;
};

struct pmf_metadata pmf_reserve_metadata(pmf_u64 bytes, pmf_u8 type);

int pmf_allocator_init_levels(struct pmf_allocator *alloc,
                              struct pmf_metadata *mt);

int pmf_claim_mmap_type(struct pmf_allocator *alloc, pmf_u8 type);

int pmf_alloc_order(struct pmf_allocator *alloc, pmf_u64 order,
                    pmf_u32 *out_idx);

int pmf_free_order(struct pmf_allocator *alloc, pmf_u32 idx, pmf_u64 order);

int pmf_free_block_range(struct pmf_allocator *alloc, pmf_u64 start,
                         pmf_u64 end);

struct pmf_alloc_result pmf_allocate(struct pmf_allocator *alloc,
                                     pmf_u64 pages);

#endif
