---
name: pdfium/avoid-redundant-subsumed-test-assertions
description: In unit and embedder tests, avoid redundant assertions and verification loops that re-check weaker conditions subsumed by exact checks or duplicate unmodified state
rubric: readability
severity: should_fix
---

**Rule.** In unit and embedder tests, do not add redundant weaker assertions or
secondary verification passes (such as checking !empty(), !IsEmpty(), non-null,
or non-zero count) when preceding or adjacent assertions already verify stronger
conditions (such as exact sizes, lengths, checksums, or exact contents).
Additionally, avoid repeating duplicate identical assertions on the same state
or running duplicate assertion loops when no intervening operations modify or
invalidate that state.

**Why.** Redundant assertions and duplicate verification loops add visual
clutter, obscure test intent, and increase test execution time without improving
test coverage or diagnostic information when a test fails.

## Examples

Bad:

```cpp
// Redundant weaker assertion subsumed by exact size:
EXPECT_EQ(525u, icc_length);
EXPECT_EQ(icc_data.size(), icc_length);
EXPECT_FALSE(icc_data.empty());

// Duplicate assertion without intervening state changes:
ASSERT_EQ(2, FPDFPage_CountObjects(page.get()));
FPDF_PAGEOBJECT page_object = FPDFPage_GetObject(page.get(), 0);
ASSERT_TRUE(page_object);
ASSERT_EQ(2, FPDFPage_CountObjects(page.get()));

// Redundant secondary verification loop:
for (int i = 0; i < 4; ++i) {
  EXPECT_EQ(GetPageChecksum(doc, i), expected_checksums[i]);
}
for (int i = 0; i < 4; ++i) {
  EXPECT_FALSE(GetPageChecksum(doc, i).empty());
}
```

Good:

```cpp
// Verify exact size and contents directly:
EXPECT_EQ(525u, icc_length);
EXPECT_EQ(icc_data.size(), icc_length);

// Assert state once unless intervening operations modify it:
ASSERT_EQ(2, FPDFPage_CountObjects(page.get()));
FPDF_PAGEOBJECT page_object = FPDFPage_GetObject(page.get(), 0);
ASSERT_TRUE(page_object);

// Single pass verifying exact checksums:
for (int i = 0; i < 4; ++i) {
  EXPECT_EQ(GetPageChecksum(doc, i), expected_checksums[i]);
}
```
