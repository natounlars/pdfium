---
name: pdfium/fpdfsdk/key-cidfont-widths-by-cid-not-gid
description: When populating PDF CIDFont /W width arrays from CIDToGIDMap data, key width entries by CID (entry index) instead of glyph index (GID)
rubric: correctness
severity: should_fix
---

**Rule.** When populating a PDF CIDFont's /W (widths) array from a CIDToGIDMap
stream or table, key the width map entries by CID (character ID, calculated from
the byte offset index offset / 2) rather than by the glyph index (glyph_index /
GID). Ensure GetGlyphWidth(glyph_index) values are indexed by their
corresponding CID so multiple CIDs mapping to the same glyph index are not
dropped.

**Why.** In PDF CIDFonts (ISO 32000-1 §9.7.4.3), /W width entries are indexed by
CID, while each 2-byte entry in CIDToGIDMap provides the GID for that CID.
Keying widths by GID causes missing width entries and corrupts font metrics
whenever multiple CIDs share a glyph.

## Examples

Bad:

```cpp
std::map<uint32_t, uint32_t> widths;
for (size_t i = 0; i < cid_to_gid_map_span.size(); i += 2) {
  uint16_t glyph_index =
      fxcrt::GetUInt16MSBFirst(cid_to_gid_map_span.subspan(i, 2));
  if (!pdfium::Contains(widths, glyph_index)) {
    widths[glyph_index] = font->GetGlyphWidth(glyph_index);
  }
}
```

Good:

```cpp
std::map<uint32_t, uint32_t> widths;
for (size_t i = 0; i < cid_to_gid_map_span.size(); i += 2) {
  uint16_t glyph_index =
      fxcrt::GetUInt16MSBFirst(cid_to_gid_map_span.subspan(i, 2));
  uint32_t cid = static_cast<uint32_t>(i) / 2;
  widths[cid] = font->GetGlyphWidth(glyph_index);
}
```
