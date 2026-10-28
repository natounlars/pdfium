---
name: pdfium/core/compute-bare-cff-cid-count-from-charset-max
description: When determining CID count for bare CFF CID-keyed fonts, compute the count from the charset table's maximum CID plus one rather than Top DICT CidCount
rubric: correctness
severity: should_fix
---

**Rule.** When determining the CID count for bare CFF CID-keyed fonts, calculate
the count as the maximum valid CID in the charset table plus one (max_cid + 1),
filtering out glyph IDs exceeding the font's glyph count. Do not rely on the
CidCount operator from the Top DICT table.

**Why.** FreeType ignores the CidCount operator in Top DICT because it is
frequently missing or unreliable in bare CID-keyed CFF fonts. Computing the
count from the maximum valid CID in the charset table ensures accurate glyph
count and metrics parity across font backends.

## Examples

Bad:

```cpp
let mut cid_count = None;
if let Ok(top_dict) = cff.top_dicts().get(0) {
    for entry in read_fonts::ps::cff::dict::entries(top_dict, None).filter_map(|e| e.ok()) {
        if let read_fonts::ps::cff::dict::Entry::CidCount(count) = entry {
            cid_count = Some(count as u32);
            break;
        }
    }
}
```

Good:

```cpp
let cid_count = if cff.is_cid() {
    charset.as_ref().and_then(|cs| {
        cs.iter()
            .filter(|(gid, _)| gid.to_u32() < cff.num_glyphs())
            .map(|(_, cid)| cid.to_u16() as u32)
            .max()
            .map(|max_cid| max_cid + 1)
    })
} else {
    None
};
```
