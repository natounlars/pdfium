---
name: pdfium/encapsulate-and-document-heuristic-limitations
description: When implementing heuristics or fuzzy matching, encapsulate the logic in a helper and document why exact matching fails alongside limitations and examples
rubric: readability
severity: should_fix
---

**Rule.** When implementing or refining imperfect heuristics, fuzzy comparisons,
or best-effort string matching, encapsulate the logic in a dedicated helper
function. Document why exact matching or simpler equality checks cannot be used
(including concrete examples of input variations necessitating looser checks),
as well as any known limitations or edge cases to aid future refinement.

**Why.** Heuristic and best-effort approximations often appear counter-intuitive
where an exact match would seem more natural. Encapsulating heuristics in helper
functions keeps call sites clean, while explaining why exact equality fails with
concrete examples prevents maintainers from breaking valid matches or
accidentally refactoring the check.

## Examples

Bad:

```cpp
// Imperfect heuristic inlined at call site without explaining why exact match
// fails or documenting known edge cases:
ByteString subst_font_name = subst_font->m_Family;
subst_font_name.Remove(' ');
absl::optional<size_t> find =
    base_font_name.Find(subst_font_name.AsStringView(), 0);
if (find.has_value() && find.value() == 0) {
  return false;
}
```

Good:

```cpp
// Encapsulate the heuristic in a helper and document why exact matching
// is impossible along with concrete examples and known limitations.
bool IsActualFontLoaded(const CFX_SubstFont* subst_font,
                        const ByteString& base_font_name) {
  // An exact match is not possible because `subst_font` family names differ
  // from PostScript names (e.g. "Times New Roman" for "TimesNewRoman,Bold"
  // and "TimesNewRomanPS-Bold").
  // Known limitation: "Book" could falsely match "Bookman".
  ByteString subst_font_name = subst_font->m_Family;
  subst_font_name.Remove(' ');
  subst_font_name.MakeLower();
  return base_font_name.Find(subst_font_name.AsStringView()) == 0;
}
```
