---
name: pdfium/preserve-zero-length-validation-in-span-refactoring
description: When refactoring pointer arithmetic or parser loops to string views or spans, preserve zero-length checks and EOF fallback returns that distinguish parse errors from valid tokens
rubric: correctness
severity: should_fix
---

**Rule.** When refactoring pointer arithmetic, parser scanning loops, or raw
bounds checks (such as `pCur <= pEnd`) to bounds-safe string views
(`ByteStringView`, `WideStringView`) or spans (`pdfium::span`, `.subspan()`,
`.First()`), do not drop zero-length checks (`nLength > 0` or `.empty()`) or EOF
fallback branches. Ensure that when empty, zero-length, or unterminated tokens
represent missing values, parse errors, or unclosed delimiters (e.g., returning
`std::nullopt` or an empty view), explicit validation is preserved before
constructing or returning the sliced span or token.

**Why.** Converting pointer loops or size accumulators to string views and spans
eliminates buffer safety hazards, but legacy loops and compound pointer bounds
also enforce syntactic validity. Removing a zero-length check or unconditionally
slicing `cur - start` after an unterminated loop alters parser semantics by
returning valid zero-length tokens or incomplete token prefixes (such as an
unclosed delimiter) instead of returning `std::nullopt` or signaling a parsing
failure.

## Examples

Bad:

```cpp
// Variant 1: Dropping length check returns a valid 0-length token instead of nullopt.
std::optional<Result> NextValue() {
  size_t nLength = SkipToChar(' ');
  return Result{eType, start.First(nLength)};
}

// Variant 2: Unconditionally slicing at loop exit returns partial token on EOF.
ByteStringView CPDF_SimpleParser::HandleName() {
  while (cur_position_ < data_.size()) {
    uint8_t ch = data_[cur_position_++];
    if (!PDFCharIsOther(ch) && !PDFCharIsNumeric(ch)) {
      --cur_position_;
      break;
    }
  }
  return ByteStringView(
      data_.subspan(start_position, cur_position_ - start_position));
}
```

Good:

```cpp
// Variant 1: Preserve explicit emptiness check before returning parsed token.
std::optional<Result> NextValue() {
  size_t nLength = SkipToChar(' ');
  if (nLength == 0) {
    return std::nullopt;
  }
  return Result{eType, start.First(nLength)};
}

// Variant 2: Preserve empty/fallback return on EOF when boundary is not reached.
ByteStringView CPDF_SimpleParser::HandleName() {
  while (cur_position_ < data_.size()) {
    uint8_t ch = data_[cur_position_];
    if (!PDFCharIsOther(ch) && !PDFCharIsNumeric(ch)) {
      return ByteStringView(
          data_.subspan(start_position, cur_position_ - start_position));
    }
    ++cur_position_;
  }
  return ByteStringView();
}
```
