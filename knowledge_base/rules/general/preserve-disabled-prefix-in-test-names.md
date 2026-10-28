---
name: pdfium/preserve-disabled-prefix-in-test-names
description: When conditionally disabling GoogleTest tests, use the all-caps MAYBE_ macro prefix and expand disabled tests using the exact DISABLED_ prefix
rubric: readability
severity: should_fix
---

**Rule.** When conditionally disabling GoogleTest tests via preprocessor macros,
use the all-caps MAYBE_ prefix for the macro name (e.g., #define
MAYBE_TestName), instantiate the test using MAYBE_TestName, and ensure disabled
branches expand to the exact DISABLED_ prefix with a trailing underscore
(DISABLED_TestName). Never use camelCase variations such as Maybe or Disabled,
and never omit the trailing underscore from DISABLED_.

**Why.** GoogleTest relies on the exact DISABLED_ prefix to skip disabled tests;
omitting the underscore or renaming the prefix to Disabled causes GoogleTest to
execute the test instead of skipping it. Using the standard all-caps MAYBE_
macro prefix makes conditionally compiled tests immediately recognizable and
consistent across test suites.

## Examples

Bad:

```cpp
// Bad: Using camelCase "Maybe" macro prefix and "Disabled" instead of "DISABLED_".
#if defined(PDF_USE_SKIA)
#define MaybeBug631912 DisabledBug631912
#else
#define MaybeBug631912 Bug631912
#endif

TEST_F(JBig2EmbedderTest, MaybeBug631912) {
  // ...
}
```

Good:

```cpp
// Good: Use MAYBE_ prefix for the macro and exact DISABLED_ prefix for the disabled test.
#if defined(PDF_USE_SKIA)
#define MAYBE_Bug631912 DISABLED_Bug631912
#else
#define MAYBE_Bug631912 Bug631912
#endif

TEST_F(JBig2EmbedderTest, MAYBE_Bug631912) {
  // ...
}
```
