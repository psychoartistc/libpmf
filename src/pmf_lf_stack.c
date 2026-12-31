#include "pmf_lf_stack.h"

int pmf_lf_stack_pop(struct pmf_order_level *lvl, pmf_u32 *out) {
  pmf_u64 old = PMF_ATOMIC_LOAD(&lvl->head, PMF_ATOMIC_ACQUIRE);

  for (;;) {
    pmf_u32 idx = pmf_head_idx(old);

    if (idx == PMF_NIL_IDX)
      return -PMF_ENOMEM;

    /* we are probably corrupted if this happens */
    if (idx >= lvl->block_count)
      return -PMF_EINVAL;

    pmf_u32 next = PMF_ATOMIC_LOAD(&lvl->next[idx], PMF_ATOMIC_RELAXED);
    pmf_u64 new_head = pmf_pack_head(next, pmf_head_tag(old) + 1);

    if (PMF_ATOMIC_CAS(&lvl->head, &old, new_head, PMF_ATOMIC_ACQUIRE,
                       PMF_ATOMIC_RELAXED)) {
      *out = idx;
      return 0;
    }
  }
}

int pmf_lf_stack_push(struct pmf_order_level *lvl, pmf_u32 idx) {
  /* index out of range */
  if (idx >= lvl->block_count || idx == PMF_NIL_IDX)
    return -PMF_EINVAL;

  pmf_u64 old_head = PMF_ATOMIC_LOAD(&lvl->head, PMF_ATOMIC_RELAXED);

  for (;;) {
    PMF_ATOMIC_STORE(&lvl->next[idx], pmf_head_idx(old_head),
                     PMF_ATOMIC_RELAXED);

    pmf_u64 new_head = pmf_pack_head(idx, pmf_head_tag(old_head) + 1);

    if (PMF_ATOMIC_CAS(&lvl->head, &old_head, new_head, PMF_ATOMIC_RELEASE,
                       PMF_ATOMIC_RELAXED))
      return 0;
  }
}
