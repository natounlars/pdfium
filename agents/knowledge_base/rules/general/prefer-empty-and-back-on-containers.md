---
name: pdfium/prefer-empty-and-back-on-containers
description: When querying emptiness or accessing boundary elements of containers and spans, prefer `.empty()`, `.front()`, and `.back()` over `.size() == 0`, `[0]`, or `[size() - 1]`
rubric: readability
severity: should_fix
---

**Rule.** Prefer standard container and span member functions such as
`.empty()`, `.front()`, and `.back()` over checking `.size() == 0` (or `!= 0`)
or indexing with `[0]` or `[size() - 1]`. Avoid caching container sizes into
temporary variables solely for emptiness checks or boundary element access when
member functions express the intent directly.

**Why.** Calling `.empty()`, `.front()`, and `.back()` communicates the intent
of querying container state and accessing boundary elements directly and
idiomatically without manual index arithmetic, explicit zero subscripts, or
redundant temporary size variables.

## Examples

Bad:

```cpp
// Bad: checking size == 0 and indexing with [size - 1]
size_t num_segments = strings.size();
if (num_segments == 0) {
  return;
}
if (!kernings.empty() && kernings[num_segments - 1] != 0) {
  ApplyKerning(kernings[num_segments - 1]);
}

// Bad: index subscripting with [0]
if (xref_list[0] > 0) {
  if (!LoadCrossRefTable(xref_list[0], /*skip=*/false)) {
    return false;
  }
}
```

Good:

```cpp
// Good: using .empty() and .back()
if (strings.empty()) {
  return;
}
if (!kernings.empty() && kernings.back() != 0) {
  ApplyKerning(kernings.back());
}

// Good: using .front()
if (xref_list.front() > 0) {
  if (!LoadCrossRefTable(xref_list.front(), /*skip=*/false)) {
    return false;
  }
}
```
