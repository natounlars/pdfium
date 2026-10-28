---
name: pdfium/guard-compile-time-tests-with-preprocessor
description: When tests or helpers depend on compile-time build flags, guard the entire test with preprocessor directives rather than using GTEST_SKIP
rubric: readability
severity: should_fix
---

**Rule.** When a test case or test helper depends on a compile-time build
configuration (such as PDF_USE_SKIA, PDF_ENABLE_V8, or PDF_ENABLE_XFA), wrap the
entire test case or helper function definition in #if defined(...) preprocessor
directives. Do not define the test unconditionally and call GTEST_SKIP() inside
the test body when the compile-time flag is disabled. Reserve GTEST_SKIP()
inside test bodies for dynamic runtime checks (such as verifying
UseSkiaRenderer()).

**Why.** Guarding entire test definitions with #if prevents unnecessary
compilation of test code and registration of skipped test fixtures when the
required compile-time build flag is absent, while keeping dynamic runtime checks
cleanly inside active test bodies.

## Examples

Bad:

```cpp
TEST_F(FPDFProgressiveEmbedderTest,
       BitmapAllocationFailureLeavesNoRenderContext) {
#if !defined(PDF_USE_SKIA)
  GTEST_SKIP() << "Requires the Skia renderer";
#else
  if (!CFX_GEModule::Get()->UseSkiaRenderer()) {
    GTEST_SKIP() << "Requires the Skia renderer";
  }
  // Test implementation...
#endif
}
```

Good:

```cpp
#if defined(PDF_USE_SKIA)
TEST_F(FPDFProgressiveEmbedderTest,
       BitmapAllocationFailureLeavesNoRenderContext) {
  if (!CFX_GEModule::Get()->UseSkiaRenderer()) {
    GTEST_SKIP() << "Requires the Skia renderer";
  }
  // Test implementation...
}
#endif  // defined(PDF_USE_SKIA)
```
