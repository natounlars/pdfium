---
name: pdfium/core/use-base-weight-for-generic-font-variation-params
description: When configuring variation parameters or querying generic substitution fonts, use parameterless getters like GetWeight() instead of passing style flags or false to GetEffectiveWeight()
rubric: readability
severity: should_fix
---

**Rule.** When configuring font variation parameters or querying metrics for
built-in generic substitution fonts (such as in
CFX_Face::AdjustVariationParams), use direct parameterless getters like
CFX_SubstFont::GetWeight() and GetSkew() rather than GetEffectiveWeight() or
GetEffectiveSkew(). Do not pass a CJK style flag or hardcode false to
conditional accessors when only the underlying base font property is needed.

**Why.** GetEffectiveWeight() and GetEffectiveSkew() apply CJK/CID-specific
style overrides that are inapplicable to generic substitution fonts.
Furthermore, passing hardcoded false to a conditional accessor adds unnecessary
indirection when direct parameterless accessors like GetWeight() and GetSkew()
directly return the base value.

## Examples

Bad:

```cpp
if (subst_font->IsBuiltInGenericFont()) {
  // Passing CJK style flag or hardcoded false to effective accessor:
  AdjustVariationParams(
      glyph_index, dest_width,
      subst_font->GetEffectiveWeight(/*font_style=*/false));
}
```

Good:

```cpp
if (subst_font->IsBuiltInGenericFont()) {
  // Use direct parameterless getter for base font weight:
  AdjustVariationParams(glyph_index, dest_width, subst_font->GetWeight());
}
```
