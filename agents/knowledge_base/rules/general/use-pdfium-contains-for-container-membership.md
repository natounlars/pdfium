---
name: pdfium/use-pdfium-contains-for-container-membership
description: When checking element or key existence in containers or maps, use pdfium::Contains instead of manual find() != end() comparisons or .count() checks
rubric: safety
severity: should_fix
---

**Rule.** When checking whether a container or map contains an element or key,
use `pdfium::Contains(container, value)` (from
`core/fxcrt/containers/contains.h`) rather than comparing `container.find(...)
!= container.end()`, `std::find(...) != container.end()`, `ranges::find(...)`,
calling `.count()`, or checking `.count() > 0`. This is especially important for
multi-element containers (such as `std::multimap` or `std::multiset`), where
`.count()` scans all matching duplicates instead of stopping at the first match.

**Why.** `pdfium::Contains()` provides a concise, readable, and idiomatic query
for container membership across sets, maps, vectors, and spans without verbose
iterator boilerplate. Furthermore, calling `.count()` on multi-element
associative containers traverses all duplicate elements in O(log N + M) time,
whereas `pdfium::Contains()` halts immediately at the first match in O(log N)
time.

## Examples

Bad:

```cpp
// Manual find() != end() iterator comparisons:
auto it = m_MapGlobal.find(propname.ToDefANSI());
if (it != m_MapGlobal.end()) {
  Process(propname);
}

// Inefficient multi-container scan and non-standard count checks:
if (!m_Multimap.count(code)) {
  m_Multimap.emplace(code, destcode);
}
if (m_Set.count(value) > 0) {
  Handle(value);
}
```

Good:

```cpp
// Idiomatic membership checks using pdfium::Contains:
if (pdfium::Contains(m_MapGlobal, propname.ToDefANSI())) {
  Process(propname);
}

// Halts at first match on multi-containers and standardizes checks:
if (!pdfium::Contains(m_Multimap, code)) {
  m_Multimap.emplace(code, destcode);
}
if (pdfium::Contains(m_Set, value)) {
  Handle(value);
}
```
