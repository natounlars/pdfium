---
name: pdfium/define-named-constexpr-constants-for-magic-numbers
description: Define named constexpr constants with explicit domain-matching types, or use defined API enumerators, for magic numbers, repeated literals, and test expectations
rubric: readability
severity: should_fix
---

**Rule.** Replace magic numbers and repeated literals (such as dimensions,
buffer thresholds, byte offsets, header lengths, domain limits, fixed span
extents, loop bounds, expectation filenames, or coordinates) with descriptive
named `constexpr` constants (or scoped enum values) declared in the narrowest
appropriate scope (inside an anonymous namespace in `.cc` files, or as `static
constexpr` in classes and functions/tests). When defining `constexpr` integer
constants, specify explicit types (such as `size_t`, `uint8_t`, `uint16_t`, or
`uint32_t`) matching the domain and variable types they interact with rather
than defaulting to `int`. In test functions, also define `static constexpr`
constants or local `const` objects for repeated strings, expectation filenames,
and object instances used across assertions, and derive expected string lengths
directly via `std::size(kConstant)`. Additionally, when assigning, passing, or
returning values defined by an API or enumeration (such as `UBiDiLevel` or
`FORMTYPE_*`), use the defined named constants or enumerators directly rather
than hardcoding raw numeric literals (with or without explanatory comments).

**Why.** Named `constexpr` constants document the semantic meaning, units, and
intent of numeric values, domain limits, and test expectations in a single
definition. Using explicit domain-matching types (e.g., `size_t`, `uint8_t`)
avoids implicit type conversions and signed/unsigned comparison warnings. Using
library and API-defined constants or enumerators directly makes code
self-documenting, eliminates redundant comments, and prevents bugs if upstream
constant values change. Centralizing values and deriving offsets, dimensions, or
string sizes (`std::size()`) from shared constants eliminates magic numbers,
prevents off-by-one counting errors and value drift, and ensures synchronized
calculations across API calls, span operations (`.first<N>()`, `.subspan<O,
N>()`), and test assertions.

## Examples

Bad:

```cpp
// Bad: Hardcoding magic numbers across span operations, domain limits, and API calls.
if (span.size() < 18) {
  return false;
}
ClampBmpHeaderOffset(buffer.first<18>());
uint32_t bi_size = fxcrt::GetUInt32LSBFirst(header.subspan<14, 4>());

// Bad: Hardcoding raw numeric literals with comments instead of API constants/enums.
UBiDiLevel para_level = UBIDI_DEFAULT_LTR;
if (direction == BaseDirection::kLeftToRight) {
  para_level = 0;  // UBIDI_LTR
}

// Bad: Defaulting to int for protocol byte limits or capacities.
constexpr int kGifMaxLzwExp = 12;

// Bad: Magic numbers, duplicate literals, and manual string lengths in tests.
EXPECT_EQ(FPDF_GetFormType(document), 3);
EXPECT_FLOAT_EQ(98.9478f, left);
EXPECT_FLOAT_EQ(98.9478f, quad.x1);
CompareBitmap(page_bitmap.get(), "blue_rectangle_alpha");
CompareBitmap(updated_bitmap.get(), "blue_rectangle_alpha");
EXPECT_EQ(2u * (13 + 1),
          FPDFAttachment_GetAttachmentDesc(attachment, buf.data(), buf.size()));
```

Good:

```cpp
// Good: Defining named constexpr constants with explicit domain types in narrowest scope.
namespace {
constexpr size_t kMinHeaderBytes = 18;
constexpr size_t kHeaderSizeOffset = 14;
constexpr uint8_t kGifMaxLzwExp = 12;
}  // namespace

if (span.size() < kMinHeaderBytes) {
  return false;
}
ClampBmpHeaderOffset(buffer.first<kMinHeaderBytes>());
uint32_t bi_size =
    fxcrt::GetUInt32LSBFirst(header.subspan<kHeaderSizeOffset, 4>());

// Good: Using API constants directly.
UBiDiLevel para_level = UBIDI_DEFAULT_LTR;
if (direction == BaseDirection::kLeftToRight) {
  para_level = UBIDI_LTR;
}

// Good: Using API enums, static constexpr constants, and std::size in tests.
EXPECT_EQ(FPDF_GetFormType(document), FORMTYPE_XFA_FOREGROUND);
static constexpr float kExpectedLeft = 98.9478f;
EXPECT_FLOAT_EQ(kExpectedLeft, left);
EXPECT_FLOAT_EQ(kExpectedLeft, quad.x1);

static constexpr char kBlueRectangleAlphaPng[] = "blue_rectangle_alpha";
CompareBitmap(page_bitmap.get(), kBlueRectangleAlphaPng);
CompareBitmap(updated_bitmap.get(), kBlueRectangleAlphaPng);

static constexpr char kExpectedDesc[] = "Hello, World!";
EXPECT_EQ(2u * std::size(kExpectedDesc),
          FPDFAttachment_GetAttachmentDesc(attachment, buf.data(), buf.size()));
```
