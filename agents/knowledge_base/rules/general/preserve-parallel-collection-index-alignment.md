---
name: pdfium/preserve-parallel-collection-index-alignment
description: When updating parallel collections that share index correspondence, do not conditionally skip insertions in one container; keep indices aligned or combine into a struct
rubric: correctness
severity: should_fix
---

**Rule.** Do not conditionally skip or filter insertions into one of multiple
parallel collections that share index correspondence. Either combine the
correlated fields into a single struct in one collection, or unconditionally
insert entries (using sentinels or empty values if needed) to preserve index
alignment, filtering elements during consumption instead.

**Why.** Selectively omitting entries from one parallel collection
desynchronizes sizes and index alignments across containers. This causes
subsequent indexed lookups or loops to access mismatched elements or read out of
bounds.

## Examples

Bad:

```cpp
// Conditionally skipping insertions desynchronizes parallel collections:
if (offset > 0) {
  xref_stream_list.push_back(offset);
}
xref_list.push_back(trailer_offset);
```

Good:

```cpp
// Option 1: Combine correlated data into a single struct:
struct XRefEntry {
  FX_FILESIZE trailer_offset;
  FX_FILESIZE stream_offset;
};
std::vector<XRefEntry> xref_entries;
xref_entries.push_back({trailer_offset, offset});

// Option 2: Preserve index alignment and filter at consumption:
xref_stream_list.push_back(offset);
xref_list.push_back(trailer_offset);
// ...
for (size_t i = 0; i < xref_list.size(); ++i) {
  if (xref_stream_list[i] > 0) {
    LoadCrossRefStream(&xref_stream_list[i]);
  }
}
```
