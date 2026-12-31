#include "pmf_allocate.h"
#include "pmf_utils.h"

struct pmf_metadata pmf_reserve_metadata(struct pmf_allocator *alloc,
                                         pmf_u64 bytes, pmf_u8 type) {
  struct pmf_mmap *mmap = pmf_get_mmap();
  struct pmf_mmap_entry *best = PMF_NULL;

  for (pmf_u64 i = 0; i < mmap->entries_count; i++) {
    struct pmf_mmap_entry *entry = &mmap->entries[i];
    if (!entry || entry->type != type)
      continue;

    if (!best || entry->length > best->length)
      best = entry;
  }

  if (best == NULL)
    return (struct pmf_metadata){.entry = PMF_NULL,
                                 .base = 0x0,
                                 .length = 0x0,
                                 .error = PMF_ENOMEM,
                                 .ok = 0};

  pmf_u64 base = pmf_align_up(best->base, (pmf_u64)PMF_PAGE_SIZE);
  pmf_u64 used = base - best->base;

  if ((pmf_u64)bytes > 0xFFFFFFFFFFFFFFFFULL - used)
    return (struct pmf_metadata){.entry = PMF_NULL,
                                 .base = 0x0,
                                 .length = 0x0,
                                 .error = PMF_EOFLOW,
                                 .ok = 0};

  used += bytes;

  pmf_u64 reserved = pmf_align_up(used, (pmf_u64)PMF_PAGE_SIZE);
  if (reserved > best->length)
    return (struct pmf_metadata){.entry = PMF_NULL,
                                 .base = 0x0,
                                 .length = 0x0,
                                 .error = PMF_ENOMEM,
                                 .ok = 0};

  return (struct pmf_metadata){.entry = best,
                               .base = best->base,
                               .length = reserved,
                               .error = 0,
                               .ok = 1};
}
