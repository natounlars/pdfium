---
name: pdfium/store-null-keys-in-pointer-maps-instead-of-dedicated-members
description: When caching or mapping values by pointer key where null is a valid case, store entries under nullptr in the map instead of adding separate member variables
rubric: design
severity: should_fix
---

**Rule.** When caching or mapping values by pointer key where a null pointer
represents a valid default, external, or fallback case, store the entry under
nullptr in the existing map rather than introducing a separate dedicated member
variable and special-case branching. Treat nullptr as a first-class key
supported natively by associative containers.

**Why.** Associative containers with pointer keys (such as std::map,
std::unordered_map, and base::flat_map) natively support nullptr as a valid key.
Consolidating null-keyed lookups into the existing map simplifies class
definitions, avoids redundant member variable memory overhead, and unifies
lookup and caching logic into a single code path.

## Examples

Bad:

```cpp
// In header:
std::map<CFX_Face*, ObservedPtr<CFX_GlyphCache>> glyph_cache_map_;
ObservedPtr<CFX_GlyphCache> ext_glyph_cache_;

// In .cpp:
if (!face) {
  if (ext_glyph_cache_) {
    return pdfium::WrapRetain(ext_glyph_cache_.Get());
  }
  auto new_cache = pdfium::MakeRetain<CFX_GlyphCache>(face);
  ext_glyph_cache_.Reset(new_cache.Get());
  return new_cache;
}
auto it = glyph_cache_map_.find(face.Get());
```

Good:

```cpp
// In header:
std::map<CFX_Face*, ObservedPtr<CFX_GlyphCache>> glyph_cache_map_;

// In .cpp:
auto it = glyph_cache_map_.find(face.Get());
if (it != glyph_cache_map_.end() && it->second) {
  return pdfium::WrapRetain(it->second.Get());
}
auto new_cache = pdfium::MakeRetain<CFX_GlyphCache>(face);
glyph_cache_map_[face.Get()].Reset(new_cache.Get());
return new_cache;
```
