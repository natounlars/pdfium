---
name: pdfium/prefer-std-min-max-clamp-over-branching
description: When bounding values or clamping subranges, use std::clamp, std::min, or std::max instead of nested min/max calls, branching if-else, or ternary expressions
rubric: readability
severity: should_fix
---

**Rule.** When restricting, bounding, or clamping numeric values, expressions,
or subrange indices to a valid range, use std::clamp(value, min_val, max_val),
std::min, or std::max instead of nested calls (such as std::min/std::max or
std::fmin/std::fmax), branching if-else blocks, or ternary expressions (a > b ?
a : b). If value and bound types differ, specify an explicit template argument
(such as std::clamp<float>(...)), performing casts once after clamping.
Additionally, when clamping a [begin, end] subrange to container limits [0,
size], clamp end to [0, size] first and then clamp begin to [0, clamped_end] to
guarantee non-inverted subranges without explicit conditional branches.

**Why.** std::clamp, std::min, and std::max directly convey range-bounding
intent in standard C++ calls, eliminating convoluted nested expressions, subtle
boundary reversal bugs, and redundant conditional branches. Clamping begin
against clamped_end guarantees 0 <= begin <= end <= size by construction.

## Examples

Bad:

```cpp
// Nested min/max calls:
uint8_t byte_val = static_cast<uint8_t>(
    std::max(std::min(f, 1.0f), 0.0f) * 255.0f + 0.5f);
int32_t min_h = static_cast<int32_t>(
    std::fmin(std::fmax(page_obj->GetRect().left, 0), page_width));

// Branching if-else with repeated casts or ternary expressions:
if (nIndex >= engine_->GetLength()) {
  current_position_ = pdfium::base::checked_cast<int32_t>(engine_->GetLength());
} else {
  current_position_ = pdfium::base::checked_cast<int32_t>(nIndex);
}
result += wc > 0x20 ? wc : 0x20;

// Redundant branch for subrange clamping:
begin_index = std::clamp(begin_index, 0, size);
end_index = std::clamp(end_index, 0, size);
if (begin_index > end_index) {
  return {container.end(), container.end()};
}
```

Good:

```cpp
// std::clamp with explicit template parameter for mixed types:
uint8_t byte_val = static_cast<uint8_t>(
    std::clamp(f, 0.0f, 1.0f) * 255.0f + 0.5f);
int32_t min_h = static_cast<int32_t>(
    std::clamp<float>(page_obj->GetRect().left, 0.0f, page_width));

// std::min / std::max with cast after bounding:
nIndex = std::min(nIndex, engine_->GetLength());
current_position_ = pdfium::base::checked_cast<int32_t>(nIndex);
result += std::max(wc, static_cast<wchar_t>(0x20));

// Clamp end first, then clamp begin to end:
end_index = std::clamp(end_index, 0, size);
begin_index = std::clamp(begin_index, 0, end_index);
return {container.begin() + begin_index, container.begin() + end_index};
```
