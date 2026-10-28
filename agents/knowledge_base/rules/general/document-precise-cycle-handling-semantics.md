---
name: pdfium/document-precise-cycle-handling-semantics
description: When documenting graph traversal or reference-counting functions with cycle handling, describe cycle resolution precisely and explicitly identify root nodes and excluded edges in examples
rubric: readability
severity: nit
---

**Rule.** When documenting graph traversal, tree walking, or reference-counting
functions that detect or break cycles, describe cycle-handling semantics
precisely rather than stating vaguely that "cycles are ignored". Clarify whether
individual cyclic back-references or back-edges are excluded or entire cyclic
subgraphs are discarded. In illustrative graph comments or diagrams, explicitly
designate the starting root node and explain which edges form cycles and are
omitted.

**Why.** Vague statements like 'cycles are ignored' leave callers unable to
determine exact traversal semantics, such as whether back-edges are excluded
from reference counts, if traversal terminates upon cycle detection, or if
entire cyclic subgraphs are dropped. Omitting the starting root node from
illustrative graph examples also makes it ambiguous which references are forward
edges versus cyclic back-references.

## Examples

Bad:

```cpp
// Returns all objects with multiple references. Cycles are ignored.
// e.g. A -> B
//      B -> C
//      C -> B
//
// returns {}, even though both A and C references B.
std::set<uint32_t> GetObjectsWithMultipleReferences(
    const CPDF_Document* document);
```

Good:

```cpp
// Returns all objects with multiple references. References that would create
// a cycle are ignored.
//
// In this example, where (A) is the root node:
//
//     A -> B
//     B -> C
//     C -> B
//
// GetObjectsWithMultipleReferences() returns {}, even though both (A) and (C)
// reference (B). Since (B) -> (C) -> (B) creates a cycle, the (C) -> (B)
// reference does not count.
std::set<uint32_t> GetObjectsWithMultipleReferences(
    const CPDF_Document* document);
```
