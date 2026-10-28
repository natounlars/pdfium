---
name: pdfium/prefer-exact-bitmap-matching-in-embedder-tests
description: In embedder tests, prefer exact bitmap matching over fuzzy comparison options; when fuzzy diffing is necessary, document the platform or OS discrepancy
rubric: testing
severity: should_fix
---

**Rule.** In embedder tests comparing rendered bitmaps (via `CompareBitmap`,
`CompareBitmapWithExpectationSuffix`, `VerifySavedDocument`, or
`VerifySavedDocumentWithExpectationSuffix`), prefer exact matching
(`kExactDiffOptions` or default) over fuzzy comparison (`kFuzzyDiffOptions`,
`kFontationsDiffOptions`, or custom `DiffOptions`). When rasterization or font
rendering differences across platforms demonstrably require fuzzy tolerance,
document the specific platform, OS version, or environment details in an
accompanying comment or issue-tracked `TODO`. Do not use fuzzy diffs for
reloaded saved documents when in-memory matching is exact, and do not leave
generic comments without identifying the environment requiring tolerance.

**Why.** Fuzzy image comparison permits minor pixel discrepancies and weakens
test assertions against visual regressions. Exact matching ensures rendering
fidelity across document modifications and serialization round-trips. When
platform-specific antialiasing or font rasterization mandates fuzzy diffing,
documenting the exact OS, platform, or graphics backend enables maintainers to
reproduce, track, and eventually clean up the workaround.

## Examples

Bad:

```cpp
// Bad: Unnecessarily relaxing saved render to fuzzy comparison:
CompareBitmapWithExpectationSuffix(page_bitmap.get(), kExpectationPng);
VerifySavedDocumentWithExpectationSuffix(kExpectationPng, kFuzzyDiffOptions);

// Bad: Using fuzzy diffs with a generic comment omitting platform details:
// TODO(crbug.com/475855993): Find out why this needs to be fuzzy.
CompareBitmapWithExpectationSuffix(bitmap.get(), kExpectationPng,
                                   kFuzzyDiffOptions);
```

Good:

```cpp
// Good: Consistently maintain exact matching across in-memory and saved renders:
CompareBitmapWithExpectationSuffix(page_bitmap.get(), kExpectationPng);
VerifySavedDocumentWithExpectationSuffix(kExpectationPng);

// Good: Document specific platform/OS details when fuzzy diff is required:
// TODO(crbug.com/475855993): Fuzzy on macOS 14.5 / Apple Silicon.
CompareBitmapWithExpectationSuffix(bitmap.get(), kExpectationPng,
                                   kFuzzyDiffOptions);
```
