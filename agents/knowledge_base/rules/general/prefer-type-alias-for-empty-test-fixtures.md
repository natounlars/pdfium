---
name: pdfium/prefer-type-alias-for-empty-test-fixtures
description: When defining a test fixture without custom members, helpers, or setup/teardown overrides, use a type alias (`using`) instead of an empty subclass
rubric: readability
severity: nit
---

**Rule.** When defining a test fixture that does not add new member variables,
helper methods, or SetUp/TearDown overrides to an existing base fixture (such as
EmbedderTest, TestWithPageModule, FXGCUnitTest, or testing::Test), declare a
type alias (`using NewTest = BaseTest;`) rather than defining an empty derived
subclass (`class NewTest : public BaseTest {};`).

**Why.** A type alias is more concise and clearly communicates to readers that
the test suite reuses the base fixture directly without introducing custom
fixture state, helpers, or lifecycle overrides.

## Examples

Bad:

```cpp
// Bad: defining an empty subclass for a test fixture that adds no members or overrides.
class FPDFProgressiveEmbedderTest : public EmbedderTest {};

TEST_F(FPDFProgressiveEmbedderTest, RenderPage) {
  // ...
}
```

Good:

```cpp
// Good: type alias clearly indicates base fixture reuse without custom state or overrides.
using FPDFProgressiveEmbedderTest = EmbedderTest;

TEST_F(FPDFProgressiveEmbedderTest, RenderPage) {
  // ...
}
```
