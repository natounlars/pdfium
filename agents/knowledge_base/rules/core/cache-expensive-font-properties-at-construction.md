---
name: pdfium/core/cache-expensive-font-properties-at-construction
description: When implementing font face wrappers or accessors, cache expensive font property queries during font construction rather than recomputing table checksums on every getter call
rubric: safety
severity: should_fix
---

**Rule.** When implementing or updating font face wrappers and property
accessors, cache the results of expensive font metadata or outline queries (such
as tricky-font detection or table checksum verification) in member fields during
font construction. Avoid re-evaluating table checksums, string comparisons, or
outline inspections on each getter invocation.

**Why.** Font metadata and tricky-font predicates are queried frequently
throughout font lifecycle and glyph rendering. Recomputing table checksums or
string inspections on every getter call introduces redundant performance
overhead, whereas caching the result at construction time makes subsequent
queries trivial field lookups.

## Examples

Bad:

```cpp
// Recomputes table checksums and string comparisons on every query:
fn is_tricky(&self) -> bool {
    let Self::Sfnt(sfnt) = self else {
        return false;
    };
    sfnt.outlines.require_interpreter()
}
```

Good:

```cpp
// Compute once during font face construction:
let is_tricky = outlines.require_interpreter();
Some(Self {
    outlines,
    is_tricky,
})

// Query cached field in getter:
fn is_tricky(&self) -> bool {
    sfnt.is_tricky
}
```
