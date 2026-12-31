# libpmf
pmf - page management framework, a lock free buddy allocator library intented for bare metal targets  
this library bears no os or libc dependency  

## integrating
change your environment includes in pmf_platform.h, add all includes to a comfortable folder and then add the source files to compilation  

## example usage (limine)
```c
/* WARNING! */
/* do not forget about pmf_platform.h */
/* please define pmf_p2v and pmf_v2p there using limine_hhdm_request *
/
static struct pmf_mmap get_mmap() {
  return (struct pmf_mmap){
      .entries = (struct pmf_mmap_entry **)memmap_request.response->entries,
      .entries_count = memmap_request.response->entry_count};
}

struct pmf_mmap *pmf_get_mmap() {
  static int cached = 0;
  static struct pmf_mmap cache;

  if (!cached) {
    cache = get_mmap();
    cached = 1;
  }

  return &cache;
}

void kmain() {
  // module_initialize_some(MOD_INIT_URGENT);
  // page_alloc_init();

  struct pmf_allocator alloc;

  /* entry types that should be counted when counting total frames */
  pmf_u64 types[3] = {LIMINE_MEMMAP_USABLE,
                      LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE,
                      LIMINE_MEMMAP_ACPI_RECLAIMABLE};

  int r;
  r = pmf_initialize_frames(&alloc, types, 3);
  assert(r >= 0);

  struct pmf_level_space lspace;
  r = pmf_metadata_bytes_needed(&alloc, &lspace);
  assert(r >= 0);

  struct pmf_metadata metadata =
      pmf_reserve_metadata(&alloc, lspace.total_bytes, LIMINE_MEMMAP_USABLE);
  assert(metadata.ok);

  /* this prevents the entries from pointing to our metadata */
  metadata.entry->base += metadata.length;
  metadata.entry->length -= metadata.length;

  r = pmf_allocator_init_levels(&alloc, &metadata, &lspace);
  assert(r >= 0);

  /* initialization is done! */
  /* this can be replaced with pmf_mmap_claim_type below */
  /* but i left this to show that pmf_free_* can also push untracked pages */
  for (pmf_u64 i = 0; i < memmap_request.response->entry_count; i++) {
    struct limine_memmap_entry *e = memmap_request.response->entries[i];

    if (e == NULL || e->type != LIMINE_MEMMAP_USABLE || e->length == 0)
      continue;

    r = pmf_free_block_range(&alloc, e->base, e->base + e->length);
    assert(r >= 0);
  }

  /* allocate one page and free it */
  struct pmf_alloc_result res = pmf_allocate(&alloc, 1);
  pr_info("0x%p, ok: %s", res.phys, res.ok ? "yes" : "no");
  r = pmf_free(&alloc, res.phys, 1);
  assert(r >= 0);
  pr_info("freed");
  hcf();
}
```
