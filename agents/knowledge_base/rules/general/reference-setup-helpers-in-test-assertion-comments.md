---
name: pdfium/reference-setup-helpers-in-test-assertion-comments
description: When documenting test assertion or verification helpers, reference the corresponding test setup helper in comments instead of duplicating test data descriptions
rubric: readability
severity: nit
---

**Rule.** In test assertion and verification helpers, reference the
corresponding test setup helper or fixture method by name in explanatory
comments instead of duplicating verbose descriptions of test input data or setup
state. Keep setup details in the setup helper as the single source of truth.

**Why.** Duplicating setup data descriptions in verification comments creates
redundant documentation that risks drifting out of sync when test fixtures
evolve. Naming the setup helper explicitly clarifies the relationship between
test setup and verification steps while directing readers to the single source
of truth.

## Examples

Bad:

```cpp
// Typed 3 English words followed by 2 Hebrew words. In the legacy `kAuto`
// implementation, the overall paragraph direction evaluates to LTR because
// of the ratio of LTR to RTL characters (3:2).
void VerifyParagraphDirection(const CPVT_Section& section) {
  EXPECT_EQ(Direction::kLTR, section.GetDirection());
}
```

Good:

```cpp
// Verifies behavior after PopulateSectionWithEnglishAndHebrew().
void VerifyParagraphDirection(const CPVT_Section& section) {
  EXPECT_EQ(Direction::kLTR, section.GetDirection());
}
```
