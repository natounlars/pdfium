---
name: pdfium/avoid-numeric-suffixes-for-loop-variables
description: When declaring local variables for elements inside loops, use clean singular nouns instead of numbered suffixes like item0 or page0
rubric: readability
severity: nit
---

**Rule.** Do not use numeric suffixes (such as `page0`, `item0`, or `doc1`) on
local variables representing generic elements inside a loop; use clean singular
nouns (such as `page`, `item`, or `doc`) instead. Reserve numbered variable
names for scopes where multiple distinct instances (such as `page0` and `page1`)
co-exist simultaneously.

**Why.** Numbered suffixes imply a specific numbered instance among multiple
distinct objects active in the same scope. In a loop body where each iteration
processes a single element, numeric suffixes are inaccurate, misleading, and
usually indicate leftover copy-pasted code from unrolled logic.

## Examples

Bad:

```cpp
for (int i = 0; i < kExpectedPageCount; ++i) {
  ScopedPage page0 = LoadScopedPage(i);
  EXPECT_TRUE(page0);
}
```

Good:

```cpp
for (int i = 0; i < kExpectedPageCount; ++i) {
  ScopedPage page = LoadScopedPage(i);
  EXPECT_TRUE(page);
}
```
