#include "pmf_allocate.h"

int pmf_allocator_init_levels(struct pmf_allocator *alloc,
                              struct pmf_metadata *mt) {
  pmf_u64 frames = PMF_ATOMIC_LOAD(&alloc->frame_count, PMF_ATOMIC_RELAXED);
}
