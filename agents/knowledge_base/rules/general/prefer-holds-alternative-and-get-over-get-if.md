---
name: pdfium/prefer-holds-alternative-and-get-over-get-if
description: When inspecting and extracting std::variant alternatives, prefer std::holds_alternative and std::get over std::get_if to avoid pointer indirection, double-dereference, and redundant checks
rubric: readability
severity: nit
---

**Rule.** When inspecting and extracting values from a `std::variant` (or
`absl::variant`), prefer checking the active alternative with
`std::holds_alternative<T>()` and accessing the value directly via
`std::get<T>()` rather than using `std::get_if<T>()`. Avoid declaring and
assigning pointers via `std::get_if<T>()` inside conditional expressions (`if
(auto* ptr = std::get_if<T>(&var))`), and never re-test with `std::get_if<T>()`
inside a block already guarded by `std::holds_alternative<T>()`. This avoids
unnecessary pointer indirection, awkward double-dereferencing (`**ptr` or
`(*ptr)->`) when the alternative is a pointer or smart pointer, and redundant
runtime tag checks.

**Why.** `std::get_if` returns a pointer (`T*`), which introduces an unnecessary
layer of pointer indirection and requires awkward double-dereference syntax
(`**ptr` or `(*ptr)->`) when `T` is a raw pointer or smart pointer (e.g.,
`std::unique_ptr<T>`). Assigning pointers in conditional statements also
degrades readability. Using `std::holds_alternative<T>()` in the condition
followed by `std::get<T>()` in the guarded body keeps conditions clear, directly
yields a reference (`T&`), and prevents redundant secondary type checks.

## Examples

Bad:

```cpp
// Bad: Assigning get_if in conditional header with double-dereference:
if (const auto* pattern =
        std::get_if<std::unique_ptr<PatternValue>>(&color_data_)) {
  (*pattern)->SetPattern(std::move(pattern_obj));
  return cs_->AsPatternCS()->GetPatternRGB(**pattern);
}

// Bad: Redundant get_if re-test inside holds_alternative guard:
if (std::holds_alternative<std::unique_ptr<PatternValue>>(color_data_)) {
  if (const auto* pattern =
          std::get_if<std::unique_ptr<PatternValue>>(&color_data_)) {
    UsePattern(**pattern);
  }
}
```

Good:

```cpp
// Good: Check alternative with holds_alternative and extract reference via get:
if (std::holds_alternative<std::unique_ptr<PatternValue>>(color_data_)) {
  const auto& pattern =
      std::get<std::unique_ptr<PatternValue>>(color_data_);
  pattern->SetPattern(std::move(pattern_obj));
  return cs_->AsPatternCS()->GetPatternRGB(*pattern);
}

// Good: Direct extraction inside guarded block without redundant checks:
if (std::holds_alternative<std::unique_ptr<PatternValue>>(color_data_)) {
  const auto& pattern =
      std::get<std::unique_ptr<PatternValue>>(color_data_);
  UsePattern(*pattern);
}
```
