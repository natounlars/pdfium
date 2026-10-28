---
name: pdfium/keep-disabled-tests-out-of-test-migrations
description: When migrating embedder tests to PNG expectation helpers, never pass MD5 checksum strings or placeholder TODOs; keep unmigrated or disabled tests on legacy CompareBitmap
rubric: correctness
severity: should_fix
---

**Rule.** When migrating embedder tests from legacy MD5 checksums to image-based
PNG expectations (`CompareBitmapToPng`, `CompareBitmapWithExpectationSuffix`),
never pass MD5 checksum strings or placeholder `TODO` comments to PNG comparison
helpers. PNG comparison helpers expect PNG reference image filename basenames
rather than hash digests. If PNG expectation images are not yet ready or tests
are disabled (e.g., `DISABLED_*`), either fully migrate them with valid PNG
expectation basenames and remove placeholder comments, or keep those tests
untouched on legacy `CompareBitmap()` with MD5 checksums until proper image
baselines are generated.

**Why.** PNG comparison helpers resolve expectations by appending platform
suffixes and `.png` extensions to filename basenames, so passing MD5 checksum
strings causes image file lookup failures. Retaining placeholder `TODO`s with
MD5 strings inside PNG helper calls creates broken or misleading tests. Keeping
disabled or unmigrated tests on legacy `CompareBitmap` MD5 comparisons avoids
test breakage and cleanly separates expectation migrations from flakiness
triage.

## Examples

Bad:

```cpp
// Bad: Passing MD5 checksum string to PNG helper on disabled test with placeholder TODO:
TEST_F(CFWLEditEmbedderTest, DISABLED_FillWithNewLineWithMultiline) {
  // TODO: Replace these checksums once we get the images.
#if BUILDFLAG(IS_LINUX) || BUILDFLAG(IS_CHROMEOS)
  const char kFilledMultilineMD5[] = "fc1f4d5fdb2c5755005fc525b0a60ec9";
#else
  const char kFilledMultilineMD5[] = "a5654e027d8b1667c20f3b86d1918003";
#endif
  ScopedFPDFBitmap page_bitmap =
      RenderLoadedPageWithFlags(page.get(), FPDF_ANNOT);
  CompareBitmapToPngWithExpectationSuffix(page_bitmap.get(),
                                          kFilledMultilineMD5);
}
```

Good:

```cpp
// Good: Leaving disabled test on legacy CompareBitmap with MD5 checksums:
// TODO(crbug.com/...): Disabled due to flakiness.
TEST_F(CFWLEditEmbedderTest, DISABLED_FillWithNewLineWithMultiline) {
#if BUILDFLAG(IS_LINUX) || BUILDFLAG(IS_CHROMEOS)
  const char kFilledMultilineMD5[] = "fc1f4d5fdb2c5755005fc525b0a60ec9";
#else
  const char kFilledMultilineMD5[] = "a5654e027d8b1667c20f3b86d1918003";
#endif
  ScopedFPDFBitmap page_bitmap =
      RenderLoadedPageWithFlags(page.get(), FPDF_ANNOT);
  CompareBitmap(page_bitmap.get(), 612, 792, kFilledMultilineMD5);
}

// Good: Fully migrating active test with proper PNG expectation basename:
TEST_F(CFWLEditEmbedderTest, FillWithNewLineWithMultiline) {
  constexpr char kFilledMultilineBasename[] = "filled_multiline";
  ScopedFPDFBitmap page_bitmap =
      RenderLoadedPageWithFlags(page.get(), FPDF_ANNOT);
  CompareBitmapToPngWithExpectationSuffix(page_bitmap.get(),
                                          kFilledMultilineBasename);
}
```
