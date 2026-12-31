#include "pmf_bitmap.h"

int pmf_bitmap_cas_bit(struct pmf_order_level *lvl, pmf_u32 idx, int expected,
                       int desired) {
  PMF_ATOMIC(pmf_u64) *word = &lvl->free_bmp[idx / 64];
  pmf_u64 mask = PMF_UINT64_C(1) << (idx % 64);

  pmf_u64 old = PMF_ATOMIC_LOAD(word, PMF_ATOMIC_RELAXED);

  for (;;) {
    int curr = (old & mask) != 0;

    if (curr != expected)
      return 0;

    /* black magick */
    pmf_u64 des_word = desired ? (old | mask) : (old & ~mask);

    if (PMF_ATOMIC_CAS(word, &old, des_word, PMF_ATOMIC_ACQ_REL,
                       PMF_ATOMIC_RELAXED))
      return 1;
  }
}

int pmf_bitmap_try_set(struct pmf_order_level *lvl, pmf_u32 idx) {
  return pmf_bitmap_cas_bit(lvl, idx, false, true);
}

int pmf_bitmap_try_clear(struct pmf_order_level *lvl, pmf_u32 idx) {
  return pmf_bitmap_cas_bit(lvl, idx, true, false);
}
