---
name: pdfium/document-container-collision-and-tie-breaking-invariants
description: When declaring containers or paired bidirectional maps with non-obvious collision-handling, tie-breaking, or cardinality divergence, document those invariants directly on member declarations
rubric: readability
severity: nit
---

**Rule.** When declaring container member variables (such as `std::map`,
`std::unordered_map`, `base::flat_map`, `std::vector`, or paired forward and
reverse lookup maps) with non-obvious collision-handling, duplicate-key
resolution, or tie-breaking invariants (such as retaining the lowest, highest,
first, or last inserted value), document those invariants in a comment directly
above or alongside the member declarations. Additionally, for paired, dual, or
bidirectional data structures, explicitly explain why container cardinalities or
entry counts may diverge (e.g., when multiple forward keys map to the same
value). Do not rely on readers inferring container invariants or retention
policies solely from container type definitions or separate insertion methods.

**Why.** Container types like `std::map` do not convey domain-specific
tie-breaking, collision-handling, or asymmetric mapping rules on their own.
Documenting container invariants directly at the member declarations clarifies
data structure semantics, explains potential entry count differences between
paired lookup tables, and prevents subtle bugs or accidental removals during
refactoring without requiring maintainers to trace through insertion call sites.

## Examples

Bad:

```cpp
// Bad: Container member declarations alone do not explain collision handling or cardinality differences.
class CPDF_ToUnicodeMap {
 private:
  // Key: charcode, Value: unicode.
  std::map<uint32_t, uint32_t> map_;
  // Key: unicode, Value: charcode.
  std::map<uint32_t, uint32_t> reverse_map_;
};
```

Good:

```cpp
// Good: Invariants, tie-breaking/collision policies, and cardinality differences are explicitly documented.
class CPDF_ToUnicodeMap {
 private:
  // Key: charcode, Value: unicode.
  std::map<uint32_t, uint32_t> map_;

  // Several charcodes may map to one unicode, so `reverse_map_` may have fewer
  // entries than `map_`. On collision, this stores the lowest charcode,
  // matching how `map_` resolves duplicate entries.
  std::map<uint32_t, uint32_t> reverse_map_;
};
```
