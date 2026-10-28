---
name: pdfium/prefer-subspans-over-iterator-arithmetic
description: When operating on container prefixes, suffixes, or subranges with standard algorithms, create a subspan via first(), last(), or subspan() instead of manual iterator offset arithmetic
rubric: readability
severity: nit
---

**Rule.** When operating on a prefix, suffix, or contiguous subrange of a
container (e.g., with standard algorithms like std::sort, std::lower_bound,
std::find), create a bounded pdfium::span (using
pdfium::span(container).first(count), .last(count), or .subspan(offset, count))
and pass its .begin() / .end() instead of performing manual iterator offset
arithmetic like container.begin() + count.

**Why.** Creating an explicit bounded pdfium::span clearly expresses subrange
bounds, eliminates verbose iterator offset declarations and manual iterator
arithmetic, reduces out-of-bounds iterator errors, and provides ergonomic bounds
checking and member operations.

## Examples

Bad:

```cpp
// Manual iterator offset arithmetic when sorting a container prefix:
std::sort(m_Luts.begin(), m_Luts.begin() + m_lut,
          [](const LutsData& arg1, const LutsData& arg2) {
            return arg1.first < arg2.first;
          });

// Manual iterator arithmetic for algorithm searches:
std::array<const uint8_t, 25>::const_iterator begin = kFontSizeSteps.begin();
std::array<const uint8_t, 25>::const_iterator end =
    kFontSizeSteps.begin() + nTotal;
auto it = std::lower_bound(begin, end, val, pred);
```

Good:

```cpp
// Slicing a span prefix for sorting:
pdfium::span<LutsData> lut_span = pdfium::make_span(m_Luts).first(m_lut);
std::sort(lut_span.begin(), lut_span.end(),
          [](const LutsData& arg1, const LutsData& arg2) {
            return arg1.first < arg2.first;
          });

// Initializing a bounded subspan prefix for searching:
auto font_span = pdfium::span(kFontSizeSteps).first(nTotal);
auto it = std::lower_bound(font_span.begin(), font_span.end(), val, pred);
```
