---
name: pdfium/order-early-returns-by-prerequisite-cost
description: When evaluating independent early-return or validation checks, order simpler, low-cost checks before checks requiring expensive queries, mutations, or allocations
rubric: safety
severity: should_fix
---

**Rule.** Order independent validation, heuristic, and early-return checks so
that cheaper checks requiring fewer prerequisites and lower computational cost
run before checks requiring extra data extraction, string manipulation, or
object queries. Avoid preparing intermediate variables, allocations, or
transformed data until simpler preceding checks have passed.

**Why.** Evaluating checks with fewer dependencies and lower computational cost
first enables early bailout without paying the cost of unnecessary string
copies, mutations, allocations, or object lookups on non-matching paths.

## Examples

Bad:

```cpp
// Extract and mutate subst_font data before simpler font check.
ByteString subst_font_name = subst_font->m_Family;
subst_font_name.Remove(' ');
if (base_font_name.Find(subst_font_name.AsStringView()) == 0) {
  return false;
}

// Cheap check that only relies on base_font_name evaluated afterwards.
if (CFX_FontMapper::GetStandardFontName(&base_font_name).has_value()) {
  return false;
}
```

Good:

```cpp
// Check standard font first before extracting and mutating subst_font data.
if (CFX_FontMapper::GetStandardFontName(&base_font_name).has_value()) {
  return false;
}

ByteString subst_font_name = subst_font->m_Family;
subst_font_name.Remove(' ');
if (base_font_name.Find(subst_font_name.AsStringView()) == 0) {
  return false;
}
```
