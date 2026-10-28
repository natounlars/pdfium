---
name: pdfium/omit-redundant-static-cast-on-safe-implicit-conversions
description: When an expression's type already matches the target type or converts safely via standard implicit conversions, omit redundant static_cast expressions
rubric: readability
severity: nit
---

**Rule.** Do not use explicit `static_cast` (or other redundant casts) when an
expression, variable, or function call already evaluates to the destination type
(such as casting a variable to its own type or casting container `.size()` or
`.length()` to `size_t`), or when standard C++ implicit conversions (such as
integer-to-floating-point widening or derived-to-base conversions) apply cleanly
without warnings or ambiguity. Pass, return, or assign matching types directly.

**Why.** Redundant `static_cast` expressions introduce visual clutter and noise
without adding type safety, correctness, or documentation value. They
misleadingly suggest to readers and reviewers that a type conversion,
truncation, or narrowing is taking place when types already match or convert
cleanly, and they increase maintenance burden if underlying types change.

## Examples

Bad:

```cpp
// Redundant cast: std::vector::size() already returns size_t.
extension->PagesInserted(index, static_cast<size_t>(page_indices.size()));

// Redundant cast: function call already returns target int type.
return static_cast<int>(
    NormalizeFontMetric(fontglyph->metrics.horiAdvance, GetUnitsPerEm()));

// Redundant cast: safe implicit widening conversion (int to float).
unsigned np = LineClip(static_cast<float>(m_Width),
                       static_cast<float>(m_Height),
                       x1, y1, x2, y2, x, y);
```

Good:

```cpp
// Pass container size directly.
extension->PagesInserted(index, page_indices.size());

// Return matching type directly.
return NormalizeFontMetric(fontglyph->metrics.horiAdvance, GetUnitsPerEm());

// Rely on safe implicit conversion.
unsigned np = LineClip(m_Width, m_Height, x1, y1, x2, y2, x, y);
```
