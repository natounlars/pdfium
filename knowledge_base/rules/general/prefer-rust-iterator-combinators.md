---
name: pdfium/prefer-rust-iterator-combinators
description: When searching, filtering, or mapping collections in Rust, prefer iterator combinators over manual index-based for loops with mutable accumulator state
rubric: readability
severity: should_fix
---

**Rule.** In Rust code, prefer using iterator combinators (such as .find(),
.filter(), .map(), .position(), and .unwrap_or_default()) when searching,
filtering, or transforming elements in collections. Avoid writing manual
index-based for loops that rely on mutable accumulator variables and explicit
break or continue control flow to locate or map values.

**Why.** Iterator combinator chains express data transformations and search
intent declaratively, eliminate error-prone mutable loop state and manual
control flow, and enable compiler optimizations such as bounds check
elimination.

## Examples

Bad:

```cpp
let mut res = 0;
for i in 0..type1.num_glyphs() {
    if type1.glyph_name(i.into()).map(|n| n == name).unwrap_or(false) {
        res = i;
        break;
    }
}
res
```

Good:

```cpp
type1
    .glyph_names()
    .find(|(_, gname)| *gname == name)
    .map(|(gid, _)| gid.to_u32())
    .unwrap_or_default()
```
