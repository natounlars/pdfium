---
name: pdfium/core/reuse-maybe-remove-subsetted-font-prefix
description: When stripping or detecting 6-letter PDF subset font prefixes (e.g. 'ABCDEF+'), use fxge::MaybeRemoveSubsettedFontPrefix() rather than re-implementing custom tag parsing and slicing
rubric: design
severity: should_fix
---

**Rule.** When detecting or stripping 6-letter PDF subset font tags (e.g.
'ABCDEF+') from font names, call fxge::MaybeRemoveSubsettedFontPrefix() instead
of manually re-implementing tag validation and substring extraction logic.

**Why.** PDF subset font names follow ISO 32000-1:2008 (Section 9.6.4) with a
6-letter uppercase ASCII tag followed by '+'. Using the centralized
fxge::MaybeRemoveSubsettedFontPrefix() helper prevents code duplication and
ensures consistent tag parsing across font loading, subsetting, and mapping.

## Examples

Bad:

```cpp
if (base_font_name.GetLength() > kTagLength &&
    base_font_name[kTagLength] == '+') {
  ByteString prefix = base_font_name.First(kTagLength);
  bool has_tag = true;
  for (char ch : prefix) {
    if (!FXSYS_IsUpperASCII(ch)) {
      has_tag = false;
      break;
    }
  }
  if (has_tag) {
    base_font_name = base_font_name.Substr(kTagLength + 1);
  }
}
```

Good:

```cpp
fxge::MaybeRemoveSubsettedFontPrefix(base_font_name);
```
