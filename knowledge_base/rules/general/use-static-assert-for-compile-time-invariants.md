---
name: pdfium/use-static-assert-for-compile-time-invariants
description: When validating invariants or bounds derived from compile-time constants or fixed-size containers, use static_assert instead of redundant runtime checks or assertions
rubric: readability
severity: should_fix
---

**Rule.** When container sizes, dimensions, or derived limits depend strictly on
compile-time constants (such as fixed-size arrays or constexpr values), evaluate
them with constexpr and enforce invariants using static_assert instead of
runtime branches (if) or runtime assertions (such as CHECK or DCHECK).

**Why.** Runtime checks and assertions on compile-time invariants create dead
code branches and unnecessary runtime overhead. Evaluating dimensions at compile
time and asserting invariants with static_assert catches bugs during compilation
and eliminates redundant runtime execution paths.

## Examples

Bad:

```cpp
size_t total = kFontSizeSteps.size();
if (IsMultiLine()) {
  total /= 4;
}
auto font_span = pdfium::make_span(kFontSizeSteps.data(), kFontSizeSteps.size()).first(total);
if (font_span.empty() || GetPlateWidth() <= 0) {
  return 0;
}
CHECK(!font_span.empty());
```

Good:

```cpp
constexpr size_t kFullSize = kFontSizeSteps.size();
constexpr size_t kQuarterSize = kFullSize / 4;
static_assert(kQuarterSize > 0, "kQuarterSize must not be zero");

if (GetPlateWidth() <= 0) {
  return 0;
}
size_t span_size = IsMultiLine() ? kQuarterSize : kFullSize;
auto font_span = pdfium::make_span(kFontSizeSteps).first(span_size);
```
