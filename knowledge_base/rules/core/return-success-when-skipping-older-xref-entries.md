---
name: pdfium/core/return-success-when-skipping-older-xref-entries
description: When populating cross-reference table or stream entries during backward incremental scans, ignore older generation entries and return success instead of error status
rubric: correctness
severity: should_fix
---

**Rule.** When parsing and populating cross-reference table or stream entries in
backward scan order for incremental updates, skip older generation or superseded
object entries and return success (true). Do not treat encountering older
generation entries as a fatal parse failure (false), as earlier revisions are
expected when scanning backwards from newest to oldest updates.

**Why.** PDF incremental updates are parsed backwards from newest to oldest
cross-reference sections, so an object encountered in an older update may have a
lower generation number than one already recorded. Returning a failure status
when encountering older entries causes valid incrementally updated documents to
fail parsing instead of preserving the newer object definition.

## Examples

Bad:

```cpp
bool CPDF_CrossRefTable::AddNormal(uint32_t obj_num,
                                   uint16_t gen_num,
                                   bool is_free,
                                   FX_FILESIZE pos) {
  auto& info = objects_info_[obj_num];
  if (info.gennum > gen_num) {
    return false;  // Aborts parsing on valid incremental updates.
  }
  info.gennum = gen_num;
  ...
  return true;
}
```

Good:

```cpp
bool CPDF_CrossRefTable::AddNormal(uint32_t obj_num,
                                   uint16_t gen_num,
                                   bool is_free,
                                   FX_FILESIZE pos) {
  auto& info = objects_info_[obj_num];
  if (info.gennum > gen_num) {
    return true;  // Skip older generation without aborting parse.
  }
  info.gennum = gen_num;
  ...
  return true;
}
```
