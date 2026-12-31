#include "pmf_allocate.h"
#include "pmf_bitmap.h"
#include "pmf_lf_stack.h"
#include "pmf_utils.h"

static int types_has(pmf_u8 target, pmf_u8 *ty, pmf_u64 count) {
  for (pmf_u64 i = 0; i < count; i++) {
    pmf_u8 type = ty[i];
    if (type == target)
      return 1;
  }
  return 0;
}

int pmf_initialize_frames(struct pmf_allocator *alloc, pmf_u8 *types,
                          pmf_u64 types_count) {
  if (pmf_unlikely(!alloc || !types || types_count == 0))
    return -PMF_EINVAL;

  struct pmf_mmap *mmap = pmf_get_mmap();
  pmf_u64 highest = 0;

  for (pmf_u64 i = 0; i < mmap->entries_count; ++i) {
    struct pmf_mmap_entry *entry = mmap->entries[i];
    if (!types_has(entry->type, types, types_count))
      continue;

    pmf_u64 end = entry->base + entry->length;
    if (end > highest)
      highest = end;
  }

  highest = pmf_align_up(highest, (pmf_u64)PMF_PAGE_SIZE << PMF_MAX_ORDER);
  PMF_ATOMIC_INIT(&alloc->frame_count, highest / PMF_PAGE_SIZE);

  return 0;
}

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

    /* i havent thought of a better way to store metadata byte count */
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

    lvl->free_bmp = (PMF_ATOMIC(pmf_u64) *)(meta + offset);
    offset += space->bmp_bytes[order];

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

int pmf_alloc_order(struct pmf_allocator *alloc, pmf_u64 order,
                    pmf_u32 *out_idx) {
  if (order > PMF_MAX_ORDER)
    return -PMF_EINVAL;

  struct pmf_order_level *lvl = &alloc->levels[order];

  for (;;) {
    pmf_u32 idx;

    if (pmf_lf_stack_pop(lvl, &idx) >= 0) {
      if (pmf_bitmap_try_clear(lvl, idx)) {
        *out_idx = idx;
        return 0;
      }
      continue;
    }

    pmf_u32 parent;
    int r = pmf_alloc_order(alloc, order + 1, &parent);
    if (r < 0)
      return r;

    pmf_u32 child0 = parent * 2;
    pmf_u32 child1 = child0 + 1;

    /* the split made an invalid child */
    if (child0 >= lvl->block_count || child1 >= lvl->block_count)
      return -PMF_EINVAL;

    /* unexpectedly already free? */
    if (!pmf_bitmap_try_set(lvl, child1))
      return -PMF_EINVAL;

    pmf_lf_stack_push(lvl, child1);
    *out_idx = child0;

    return 0;
  }
}

int pmf_free_order(struct pmf_allocator *alloc, pmf_u32 idx, pmf_u64 order) {
  if (pmf_unlikely(!alloc))
    return -PMF_EINVAL;

  for (;;) {
    if (order > PMF_MAX_ORDER)
      return -PMF_EINVAL;

    struct pmf_order_level *lvl = &alloc->levels[order];

    if (idx >= lvl->block_count || idx == PMF_NIL_IDX)
      return -PMF_EINVAL;

    if (order >= PMF_MAX_ORDER) {
      if (!pmf_bitmap_try_set(lvl, idx))
        return -PMF_DBFREE;

      pmf_lf_stack_push(lvl, idx);
      return 0;
    }

    pmf_u32 buddy = idx ^ 1u;
    if (buddy < lvl->block_count && pmf_bitmap_try_clear(lvl, buddy)) {
      idx >>= 1;
      ++order;
      continue;
    }

    if (!pmf_bitmap_try_set(lvl, idx))
      return -PMF_DBFREE;

    pmf_lf_stack_push(lvl, idx);
    return 0;
  }
}

int pmf_free_block_range(struct pmf_allocator *alloc, pmf_u64 start,
                         pmf_u64 end) {
  if (start > end || (start % PMF_PAGE_SIZE) != 0 || (end % PMF_PAGE_SIZE) != 0)
    return -PMF_EINVAL;

  pmf_u64 addr = start;

  while (addr < end) {
    pmf_u64 remaining = end - addr;
    pmf_u64 order = 0;

    while (order < PMF_MAX_ORDER) {
      pmf_u64 chunk = (pmf_u64)PMF_PAGE_SIZE << (order + 1);

      if (chunk > remaining || (addr % chunk) != 0)
        break;

      ++order;
    }

    int r = pmf_free_order(alloc, (pmf_u32)((addr / PMF_PAGE_SIZE) >> order),
                           order);
    if (r < 0)
      return r;

    addr += (pmf_u64)PMF_PAGE_SIZE << order;
  }
  return 0;
}

pmf_u64 pmf_free_page_count(struct pmf_allocator *alloc) {
  if (pmf_unlikely(!alloc))
    return -PMF_EINVAL;

  pmf_u64 total = 0;
  for (pmf_u64 order = 0; order <= PMF_MAX_ORDER; ++order) {
    struct pmf_order_level *lvl = &alloc->levels[order];

    pmf_u64 words = pmf_div_ceil(lvl->block_count, 64);

    for (pmf_u64 w = 0; w < words; ++w) {
      pmf_u64 bits = PMF_ATOMIC_LOAD(&lvl->free_bmp[w], PMF_ATOMIC_RELAXED);
      total += (pmf_u64)pmf_popcntll(bits) << order;
    }
  }

  return total;
}

struct pmf_alloc_result pmf_allocate(struct pmf_allocator *alloc,
                                     pmf_u64 count) {
  if (count == 0)
    return (struct pmf_alloc_result){.phys = 0x0, .error = PMF_EINVAL, .ok = 0};

  pmf_u64 order = pmf_order_for_count(count);
  if (order > PMF_MAX_ORDER)
    return (struct pmf_alloc_result){.phys = 0x0, .error = PMF_BADORD, .ok = 0};

  pmf_u32 block;
  int r = pmf_alloc_order(alloc, order, &block);
  if (r < 0)
    return (struct pmf_alloc_result){.phys = 0x0, .error = -r, .ok = 0};

  pmf_u64 pfn = (pmf_u64)block << order;

  return (struct pmf_alloc_result){
      .phys = pfn * PMF_PAGE_SIZE, .error = 0, .ok = 1};
}

int pmf_claim_mmap_type(struct pmf_allocator *alloc, pmf_u64 type) {
  struct pmf_mmap *mmap = pmf_get_mmap();

  for (pmf_u64 i = 0; i < mmap->entries_count; ++i) {
    struct pmf_mmap_entry *e = mmap->entries[i];

    if (!e || e->type != type)
      continue;

    int r = pmf_free_block_range(alloc, e->base, e->length);
    if (r < 0)
      return r;
  }
  return 0;
}

int pmf_free(struct pmf_allocator *alloc, pmf_u64 at, pmf_u64 count) {
  if (count == 0)
    return -PMF_EINVAL;

  pmf_u64 order = pmf_order_for_count(count);

  if (order > PMF_MAX_ORDER)
    return -PMF_BADORD;

  /* not page aligned */
  if ((at % PMF_PAGE_SIZE) != 0)
    return -PMF_EINVAL;

  pmf_u64 pfn = at / PMF_PAGE_SIZE;

  /* not aligned to the order */
  if ((pfn & (((pmf_u64)1 << order) - 1)) != 0)
    return -PMF_EINVAL;

  return pmf_free_order(alloc, (pmf_u32)(pfn >> order), order);
  // return r;
}
