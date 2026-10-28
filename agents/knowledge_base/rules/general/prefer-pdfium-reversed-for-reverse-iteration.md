---
name: pdfium/prefer-pdfium-reversed-for-reverse-iteration
description: When iterating over a container or span in reverse order, use pdfium::Reversed() in a range-based loop instead of manual reverse index loops
rubric: readability
severity: should_fix
---

**Rule.** Use `pdfium::Reversed()` (from `core/fxcrt/containers/adapters.h`) in
range-based `for` loops when iterating over a reversible container or span in
reverse order. Avoid manual reverse index arithmetic, ternary start/end/step
calculations, or manual reverse iterator boilerplate when reverse range
iteration suffices.

**Why.** `pdfium::Reversed()` provides clear and idiomatic reverse iteration in
range-based `for` loops, eliminating error-prone index calculations,
out-of-bounds risks, and convoluted ternary loop controls.

## Examples

Bad:

```cpp
int32_t start = is_rtl ? segment.start + segment.count - 1 : segment.start;
int32_t end = is_rtl ? segment.start - 1 : segment.start + segment.count;
int32_t step = is_rtl ? -1 : 1;
for (int32_t i = start; i != end; i += step) {
  int32_t w = pLine->line_info_.nBeginWordIndex + i;
  if (fxcrt::IndexInBounds(word_array_, w)) {
    CPVT_WordInfo* word_info = word_array_[w].get();
    // ...
  }
}
```

Good:

```cpp
if (is_rtl) {
  for (const auto& word : pdfium::Reversed(segment_words)) {
    word->fWordX = fPosX - fMinX;
    // ...
  }
} else {
  for (const auto& word : segment_words) {
    word->fWordX = fPosX - fMinX;
    // ...
  }
}
```
