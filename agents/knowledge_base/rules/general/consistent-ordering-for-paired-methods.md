---
name: pdfium/consistent-ordering-for-paired-methods
description: When declaring, defining, or testing paired or complementary methods across headers, source files, and tests, maintain consistent relative ordering and parallel naming
rubric: readability
severity: should_fix
---

**Rule.** Maintain consistent relative ordering and parallel naming for paired,
complementary, or symmetric methods and their corresponding unit test cases
(such as Left/Right, Top/Bottom, Min/Max, or Start/End) across header
declarations, implementation definitions, and test files. Do not invert relative
declaration order between headers and source files, and do not use disparate or
asymmetric test names for companion methods (e.g., pairing
BidiStringSetDirectionLeft with BidiStringReverse instead of
BidiStringSetDirectionRight).

**Why.** Consistent ordering and parallel naming reduce cognitive load, avoid
transposition errors, and make companion methods and test cases predictable to
locate, navigate, and maintain across the codebase.

## Examples

Bad:

```cpp
// Inverted declaration order between header and source
// fx_bidi.h declares SetOverallDirectionLeft() before SetOverallDirectionRight()
void CFX_BidiString::SetOverallDirectionRight() {}
void CFX_BidiString::SetOverallDirectionLeft() {}

// Disparate test case naming for companion methods
TEST(fxcrt, BidiStringSetDirectionLeft) { ... }
TEST(fxcrt, BidiStringReverse) { ... }  // Tests SetOverallDirectionRight()
```

Good:

```cpp
// Consistent declaration order across header and source
// fx_bidi.h declares SetOverallDirectionLeft() before SetOverallDirectionRight()
void CFX_BidiString::SetOverallDirectionLeft() {}
void CFX_BidiString::SetOverallDirectionRight() {}

// Parallel and consistent test case naming
TEST(fxcrt, BidiStringSetDirectionLeft) { ... }
TEST(fxcrt, BidiStringSetDirectionRight) { ... }
```
