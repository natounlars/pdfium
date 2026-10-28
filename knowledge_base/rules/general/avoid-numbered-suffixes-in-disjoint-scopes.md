---
name: pdfium/avoid-numbered-suffixes-in-disjoint-scopes
description: When declaring variables or constants across mutually disjoint scopes or conditional branches, use consistent descriptive names rather than artificial numbered suffixes
rubric: readability
severity: should_fix
---

**Rule.** Do not add numbered suffixes (such as `var1`, `var2` or `kValues1`,
`kValues2`) to variables or constants that reside in completely separate,
non-overlapping scopes or conditional branches. Use the same descriptive
identifier across disjoint scopes to maintain naming clarity and avoid
artificial divergence.

**Why.** Variables and constants in disjoint scopes cannot shadow or conflict
with each other. Adding artificial numeric suffixes creates unnecessary naming
divergence and makes parallel branches harder to compare and maintain.

## Examples

Bad:

```cpp
const char* GetExpectedChecksum(int page_index) {
  if (UseAlternativeRenderer()) {
    static constexpr const char* kChecksums1[] = {"abc", "def"};
    return kChecksums1[page_index];
  }
  static constexpr const char* kChecksums2[] = {"123", "456"};
  return kChecksums2[page_index];
}
```

Good:

```cpp
const char* GetExpectedChecksum(int page_index) {
  if (UseAlternativeRenderer()) {
    static constexpr const char* kChecksums[] = {"abc", "def"};
    return kChecksums[page_index];
  }
  static constexpr const char* kChecksums[] = {"123", "456"};
  return kChecksums[page_index];
}
```
