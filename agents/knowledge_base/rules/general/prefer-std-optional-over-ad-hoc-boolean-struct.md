---
name: pdfium/prefer-std-optional-over-ad-hoc-boolean-struct
description: Use std::optional<T> for optional, missing, or fallible values instead of primitive sentinels (0, -1), sentinel enums, or ad-hoc boolean structs
rubric: readability
severity: should_fix
---

**Rule.** When representing optional, missing, uninitialized, or fallible values
in member variables, parameters, or function return types, use
`std::optional<T>` (returning or assigning `std::nullopt` for absence) instead
of ad-hoc alternatives. Do not use magic primitive sentinels (such as `0`, `-1`,
or negative bounds), one-off enum types with sentinel values (`kNone`,
`kUnknown`, `kInvalid`), or ad-hoc wrapper structs containing boolean success
flags (such as `struct Result { bool success; T value; };`). Check presence via
`.has_value()` (or boolean conversion) and access values via `.value()` or
`.value_or()` rather than sentinel comparisons or flag checks.

**Why.** Using `std::optional<T>` expresses presence or absence directly in the
C++ type system, eliminating ambiguous sentinel values that might collide with
valid domain data (such as valid 0 or negative weights/indices). It avoids
defining boilerplate one-off structs and sentinel enums, removes intermediate
mapping or switch conversions, prevents accidental operations on uninitialized
data, and integrates cleanly with standard C++ idioms.

## Examples

Bad:

```cpp
// Bad: Primitive sentinel values (e.g. 0, -1) to represent unset state.
int font_weight_ = 0;
std::optional<int> GetFontWeight() const {
  if (font_weight_ > 0) {
    return font_weight_;
  }
  return CalculateFallbackFontWeight();
}

// Bad: Ad-hoc struct with boolean success flag or one-off sentinel enum.
struct ColorReturn {
  bool success;
  FX_RGB_STRUCT<float> color;
};
ColorReturn GetColor() const;

enum class ByteOrderMark { kNone, kUtf8, kUtf16Be, kUtf16Le };
ByteOrderMark DetectByteOrderMark(pdfium::span<const uint8_t> bytes);
```

Good:

```cpp
// Good: Explicitly representing optional state with std::optional.
std::optional<int> font_weight_;
std::optional<int> GetFontWeight() const {
  if (font_weight_.has_value()) {
    return font_weight_.value();
  }
  return CalculateFallbackFontWeight();
}

// Good: Returning std::optional<T> directly instead of ad-hoc structs/enums.
std::optional<FX_RGB_STRUCT<float>> GetColor() const;

std::optional<FX_CodePage> DetectByteOrderMark(
    pdfium::span<const uint8_t> bytes);
```
