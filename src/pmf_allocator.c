#include "pmf_allocate.h"
#include "pmf_lf_stack.h"
#include "pmf_utils.h"

int pmf_metadata_bytes_needed(struct pmf_allocator *alloc,
                              struct pmf_level_space *out) {
  if (pmf_unlikely(!out || !alloc))
    return -PMF_EINVAL;

  pmf_u64 frames = PMF_ATOMIC_LOAD(&alloc->frame_count, PMF_ATOMIC_RELAXED);

  for (pmf_u64 order = 0; order <= PMF_MAX_ORDER; ++order) {
    pmf_u64 block_cnt = pmf_div_ceil(frames, 1ULL << order);

    if (block_cnt > 0xFFFFFFFF)
      return -PMF_EOFLOW;

    struct pmf_order_level *lvl = &alloc->levels[order];
    lvl->block_count = block_cnt;

    out->next_bytes[order] =
        pmf_align_up(block_cnt * sizeof(pmf_u32), PMF_CACHE_ALIGN);

    pmf_u64 words = pmf_div_ceil(block_cnt, 64);
    out->bmp_bytes[order] =
        pmf_align_up(words * sizeof(pmf_u64), PMF_CACHE_ALIGN);
    out->total_bytes += out->next_bytes[order] + out->bmp_bytes[order];
  }

  return 0;
}

int pmf_allocator_init_levels(struct pmf_allocator *alloc,
                              struct pmf_metadata *mt,
                              struct pmf_level_space *space) {
  if (pmf_unlikely(!space || !alloc || !mt))
    return -PMF_EINVAL;

  /* we assume the metadata is mapped and other */
  /* machinery has been done to it*/
  pmf_u8 *meta = pmf_p2v(mt->base);

  pmf_u64 offset = 0;
  for (pmf_u64 order = 0; order <= PMF_MAX_ORDER; ++order) {
    struct pmf_order_level *lvl = &alloc->levels[order];

    lvl->next = (PMF_ATOMIC(pmf_u32) *)((pmf_u64)meta + offset);
    offset += space->next_bytes[order];

    /* initialize next pointers */
    for (pmf_u64 i = 0; i < lvl->block_count; ++i)
      PMF_ATOMIC_INIT(&lvl->next[i], PMF_NIL_IDX);

    pmf_u64 words = pmf_div_ceil(lvl->block_count, 64);

    /* initialize bitmap */
    for (pmf_u64 i = 0; i < words; ++i)
      PMF_ATOMIC_INIT(&lvl->free_bmp[i], 0);

    /* initialzie lf stack */
    PMF_ATOMIC_INIT(&lvl->head, pmf_pack_head(PMF_NIL_IDX, 0));
  }

  return 0;
}
