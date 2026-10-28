---
name: pdfium/inline-expected-aggregates-in-test-assertions
description: When asserting expected aggregate structs in test comparisons, pass single-use expected values inline as braced initializers instead of declaring mutable locals or numbered constants
rubric: readability
severity: should_fix
---

**Rule.** In test comparisons and assertions verifying aggregate structures or
geometry objects (such as `FS_MATRIX`, `FS_RECTF`, `FS_RECT_DOUBLE`, or
`CFX_PointF`), pass single-use expected values inline as braced initializer
lists directly to the comparison helper or assertion. Avoid declaring mutable
local variables that get reassigned across test steps or defining multiple
numbered constants (such as `kExpectedMatrix1`, `kExpectedMatrix2`) for
single-use values.

**Why.** Inlining expected aggregate values directly at the assertion call site
eliminates visual clutter from numbered single-use constants and prevents
accidental state pollution or copy-paste bugs caused by reusing and reassigning
mutable local variables across multiple test steps.

## Examples

Bad:

```cpp
FS_MATRIX expected_matrix;
expected_matrix = {1.0f, 1.5f, 2.0f, 0.5f, 200.0f, 200.0f};
CompareFS_MATRIX(expected_matrix, matrix);

// Or declaring numbered single-use constants:
static constexpr FS_MATRIX kExpectedMatrix1 = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
CompareFS_MATRIX(kExpectedMatrix1, matrix);
```

Good:

```cpp
CompareFS_MATRIX({1.0f, 1.5f, 2.0f, 0.5f, 200.0f, 200.0f}, matrix);
```
