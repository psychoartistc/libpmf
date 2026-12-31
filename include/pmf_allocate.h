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

struct pmf_level_space {
  pmf_u64 next_bytes[PMF_MAX_ORDER + 1];
  pmf_u64 bmp_bytes[PMF_MAX_ORDER + 1];
  pmf_u64 total_bytes;
};

int pmf_initialize_frames(struct pmf_allocator *alloc, pmf_u8 *types,
                          pmf_u64 types_count);

int pmf_metadata_bytes_needed(struct pmf_allocator *alloc,
                              struct pmf_level_space *out);

struct pmf_metadata pmf_reserve_metadata(struct pmf_allocator *alloc,
                                         pmf_u64 bytes, pmf_u8 type);

int pmf_allocator_init_levels(struct pmf_allocator *alloc,
                              struct pmf_metadata *mt,
                              struct pmf_level_space *space);

int pmf_claim_mmap_type(struct pmf_allocator *alloc, pmf_u64 type);

int pmf_alloc_order(struct pmf_allocator *alloc, pmf_u64 order,
                    pmf_u32 *out_idx);

int pmf_free_order(struct pmf_allocator *alloc, pmf_u32 idx, pmf_u64 order);

int pmf_free_block_range(struct pmf_allocator *alloc, pmf_u64 start,
                         pmf_u64 end);

pmf_u64 pmf_free_page_count(struct pmf_allocator *alloc);

struct pmf_alloc_result pmf_allocate(struct pmf_allocator *alloc,
                                     pmf_u64 pages);

int pmf_free(struct pmf_allocator *alloc, pmf_u64 at, pmf_u64 count);

#endif
