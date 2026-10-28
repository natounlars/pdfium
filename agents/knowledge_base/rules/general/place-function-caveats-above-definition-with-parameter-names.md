---
name: pdfium/place-function-caveats-above-definition-with-parameter-names
description: When documenting function-level caveats, heuristics, or limitations, place comments above the function definition and reference concrete parameter names and return values
rubric: readability
severity: nit
---

**Rule.** Place function-level caveats, limitations, heuristics, and overall
behavior descriptions directly above the function declaration or definition
rather than burying them inside the function body. When illustrating non-ideal
behaviors, edge cases, or false positives/negatives, describe them concretely in
terms of the function's parameter names (wrapped in backticks) and expected
return values rather than using generic prose.

**Why.** Function-level comments placed above the definition or declaration are
immediately visible to readers before inspecting the implementation. Framing
edge cases and heuristics around concrete parameter names and return values
makes caveats precise, verifiable, and directly relatable to the signature.

## Examples

Bad:

```cpp
bool IsActualFontLoaded(const CFX_SubstFont* subst_font,
                        const ByteString* base_font_name) {
  // The following is not a perfect solution and can be further improved.
  // For example, the typeface "Book" can potentially match "Book Country"
  // or "Bookman", but they are not in the same font family.
  ByteString subst_font_name = subst_font->m_Family;
  ...
}
```

Good:

```cpp
// The following is not a perfect solution and can be further improved.
// For example, if `subst_font` is "Book" and `base_font_name` is "Bookman",
// this function will return true even though the actual font "Bookman"
// is not loaded.
bool IsActualFontLoaded(const CFX_SubstFont* subst_font,
                        const ByteString* base_font_name) {
  ByteString subst_font_name = subst_font->m_Family;
  ...
}
```
