#ifndef PMF_PLATFORM_H_
#define PMF_PLATFORM_H_

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define pmf_alignas(x) _Alignas(x)

#define pmf_popcntll(n) __builtin_popcountll(n);

#define pmf_likely(x) __builtin_expect(!!(x), 1)
#define pmf_unlikely(x) __builtin_expect(!!(x), 0)

#define pmf_unreachable() (__builtin_unreachable())

typedef uint64_t pmf_u64;
typedef uint32_t pmf_u32;
typedef uint16_t pmf_u16;
typedef uint8_t pmf_u8;

typedef int64_t pmf_i64;
typedef int32_t pmf_i32;
typedef int16_t pmf_i16;
typedef int8_t pmf_i8;

/* !!!! ONLY IF SIZEOF(UNSIGNED LONG) == 8 */
/* 64 bit systems */
#define PMF_UINT64_C(c) c##UL

/* !!!! ONLY IF SIZEOF(UNSIGNED LONG LONG) == 8 */
/* 32 bit systems */
// #define PMF_UINT64_C(c) c##ULL

#define PMF_ATOMIC(x) _Atomic(x)
#define PMF_ATOMIC_INIT(obj, x) atomic_init(obj, x)
#define PMF_ATOMIC_RELAXED memory_order_relaxed
#define PMF_ATOMIC_RELEASE memory_order_release
#define PMF_ATOMIC_ACQUIRE memory_order_acquire
#define PMF_ATOMIC_SEQ_CST memory_order_seq_cst
#define PMF_ATOMIC_ACQ_REL memory_order_acq_rel

#define PMF_ATOMIC_LOAD(obj, order) atomic_load_explicit(obj, order)
#define PMF_ATOMIC_STORE(obj, obj2, order)                                     \
  atomic_store_explicit(obj, obj2, order)
#define PMF_ATOMIC_CAS(obj, old, desired, order1, order2)                      \
  atomic_compare_exchange_weak_explicit(obj, old, desired, order1, order2)

#define PMF_ATOMIC_FETCH_ADD(obj, int, order)                                  \
  atomic_fetch_add_explicit(obj, int, order)

#define PMF_ATOMIC_FETCH_SUB(obj, int, order)                                  \
  atomic_fetch_sub_explicit(obj, int, order)

#define PMF_NULL NULL

/*
 * struct pmf_mmap_entry {
 *  pmf_u64 base;
 *  pmf_u64 length;
 *  pmf_u8 type;
 * };*/

/*
 * struct pmf_mmap {
 *  struct pmf_mmap_entry *entries;
 *  pmf_u64 entries_count;
 * }; */
/* this should return a memory map */
struct pmf_mmap *pmf_get_mmap();

/* these use an hhdm offset as an example */
static inline void *pmf_p2v(pmf_u64 p) {
  return (void *)(p + 0x0000800000000000);
}

static inline pmf_u64 pmf_v2p(void *p) {
  return (pmf_u64)p - 0x0000800000000000;
}

#endif
