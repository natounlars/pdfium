---
name: pdfium/accurately-name-test-golden-expectations
description: When naming test expectation constants and golden image basenames, accurately describe applied modifications and transformations rather than reusing unmodified fixture names
rubric: readability
severity: should_fix
---

**Rule.** In unit, embedder, and rendering tests, name image expectation
constants and golden artifact basenames (such as `k*Png` constants and arguments
to `CompareBitmapWithExpectationSuffix()` or `VerifySavedDocument()`) to
describe the specific modification (e.g., removing, adding, or mutating page
objects) or transformation (e.g., scaled vs. as-is rendered) being verified. Do
not reuse unmodified base document fixture names for modified states, and avoid
misleading or inaccurate qualifier suffixes (such as labeling an as-is rendered
image `_scaled` when no scaling was performed).

**Why.** Reusing unmodified base document names for modified pages suggests the
golden expectation depicts the original fixture rather than the altered state.
Similarly, inaccurate qualifier suffixes obscure what transformation or
rendering mode the test is asserting. Accurate names make test intent
immediately obvious during code review and avoid confusion when diagnosing
rendering test failures or updating golden expectations.

## Examples

Bad:

```cpp
// Bad: Golden expectation name indicates scaling, but the test renders the image as-is.
CompareBitmapWithExpectationSuffix(bitmap.get(),
                                   "embedded_images_33_scaled");

// Bad: Reuses unmodified base PDF fixture name despite removing page objects.
static constexpr char kHelloWorldSplitStreamsPng[] =
    "hello_world_split_streams";
EXPECT_TRUE(FPDFPage_RemoveObject(page.get(), page_obj));
EXPECT_TRUE(FPDFPage_GenerateContent(page.get()));
CompareBitmapWithExpectationSuffix(bitmap.get(), kHelloWorldSplitStreamsPng);
```

Good:

```cpp
// Good: Golden expectation name accurately reflects rendering in its default state.
CompareBitmapWithExpectationSuffix(bitmap.get(),
                                   "embedded_images_33_rendered");

// Good: Constant and artifact basename describe the specific modification under test.
static constexpr char kHelloWorldSplitStreamsRemovedHelloWorldPng[] =
    "hello_world_split_streams_removed_hello_world";
EXPECT_TRUE(FPDFPage_RemoveObject(page.get(), page_obj));
EXPECT_TRUE(FPDFPage_GenerateContent(page.get()));
CompareBitmapWithExpectationSuffix(bitmap.get(),
                                   kHelloWorldSplitStreamsRemovedHelloWorldPng);
```
