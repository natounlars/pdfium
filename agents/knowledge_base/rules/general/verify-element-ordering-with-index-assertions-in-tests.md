---
name: pdfium/verify-element-ordering-with-index-assertions-in-tests
description: When testing operations that reorder, move, or import elements, assert expected elements at each specific target index instead of multiset comparisons
rubric: testing
severity: nit
---

**Rule.** In unit and embedder tests that exercise element reordering, movement,
or page imports, assert the expected element, object, or page checksum at each
specific destination index. Do not verify ordering by comparing unordered sets
or multisets.

**Why.** Comparing unordered sets or multisets only verifies aggregate element
preservation (that all items exist in some permutation), failing to detect
ordering regressions, incorrect insertion positions, or off-by-one destination
index errors. Explicit index-by-index checks strictly validate the final
sequence and keep test assertions concise.

## Examples

Bad:

```cpp
// Loose multiset comparison fails to verify exact destination indices
std::multiset<std::string> set_before(checksums_before.begin(), checksums_before.end());
std::multiset<std::string> set_after(checksums_after.begin(), checksums_after.end());
EXPECT_EQ(set_before, set_after);
```

Good:

```cpp
// Explicit index-by-index assertions verify exact ordering
EXPECT_EQ(GetPageChecksum(dest_doc, 4), source_doc_checksums[0]);
EXPECT_EQ(GetPageChecksum(dest_doc, 5), source_doc_checksums[3]);
EXPECT_EQ(GetPageChecksum(dest_doc, 6), source_doc_checksums[1]);
EXPECT_EQ(GetPageChecksum(dest_doc, 7), dest_doc_checksums[4]);
```
