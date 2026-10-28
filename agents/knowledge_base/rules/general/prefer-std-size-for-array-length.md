---
name: pdfium/prefer-std-size-for-array-length
description: Use std::size(array), std::ssize(), or container .size() for array lengths, loop bounds, and API arguments instead of hardcoded numeric literals, sizeof arithmetic, or redundant size constants
rubric: readability
severity: should_fix
---

**Rule.** Use `std::size(array)` (or `std::ssize(array)` in signed contexts, or
container `.size()`) to determine element counts for fixed-size arrays and
compile-time tables when checking bounds, writing loop conditions, passing
buffer lengths to APIs, or asserting dimensions. Do not use hardcoded integer
literals, manual `sizeof(arr) / sizeof(arr[0])` arithmetic, or separate
redundant size constants (e.g. `constexpr size_t kTableSize = std::size(kTable)`
or `constexpr size_t kTableSize = 4`). When container dimensions must be shared
across type definitions and assertions, use a single shared `constexpr` constant
or query `.size()` directly.

**Why.** Hardcoding numeric literals or duplicating size constants across array
definitions, API calls, assertions, and loop bounds creates magic numbers and
desynchronization bugs if array capacity changes. Calling `std::size()` computes
element counts directly from the array at compile time, eliminating redundant
constants and legacy `sizeof` boilerplate while preventing buffer overflows,
truncation, and stale test assertions.

## Examples

Bad:

```cpp
// Hardcoded literal in API call or loop bound:
constexpr float kDashArray[] = {2.5f, 3.6f};
EXPECT_TRUE(FPDFPageObj_SetDashArray(path, kDashArray, 2, kDashPhase));

unsigned short buffer[128] = {};
ASSERT_EQ(9, FPDFText_GetText(textpage.get(), 0, 128, buffer));

// Redundant size constants or manual sizeof arithmetic:
constexpr uint16_t kTable[] = {1, 2, 3, 4};
constexpr size_t kTableSize = sizeof(kTable) / sizeof(kTable[0]);
CHECK_LT(idx, kTableSize);
```

Good:

```cpp
// Use std::size() directly for array bounds and API arguments:
constexpr float kDashArray[] = {2.5f, 3.6f};
EXPECT_TRUE(FPDFPageObj_SetDashArray(path, kDashArray,
                                     std::size(kDashArray), kDashPhase));

unsigned short buffer[128] = {};
ASSERT_EQ(9, FPDFText_GetText(textpage.get(), 0, std::size(buffer), buffer));

// Query std::size() directly at point of use:
constexpr uint16_t kTable[] = {1, 2, 3, 4};
CHECK_LT(idx, std::size(kTable));
```
