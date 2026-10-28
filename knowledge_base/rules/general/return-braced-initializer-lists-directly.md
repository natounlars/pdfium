---
name: pdfium/return-braced-initializer-lists-directly
description: When returning structs, aggregates, points, or fixed container sequences, return braced initializer lists directly instead of declaring and mutating local variables
rubric: readability
severity: nit
---

**Rule.** When returning struct, aggregate, point/coordinate values (such as
CFX_PointF or CFX_RectF), or fixed container/sequence results (such as
DataVector or std::vector), return braced initializer lists directly (e.g.
`return {x, y};`, `return {0, val, 128};`, or `return {};`) from each branch.
Avoid declaring a mutable local return variable or container that is
conditionally populated or resized across branches, and omit redundant else
blocks after early returns.

**Why.** Direct braced returns make each return path explicit and
self-contained, eliminate mutable local variables and manual sizing boilerplate,
prevent partial initialization bugs across branches, and simplify control flow.

## Examples

Bad:

```cpp
// Bad: Mutating struct fields across branches.
CFX_PointF ret;
if (IsVertWritingCIDFont(cid_font)) {
  ret.y = curpos;
} else {
  ret.x = curpos * horz_scale;
}
return ret;

// Bad: Mutating container for empty or fixed sequences.
DataVector<uint8_t> result;
if (src_span.empty())
  return result;
if (src_span.size() == 1) {
  result.resize(3);
  result[0] = 0;
  result[1] = src_span[0];
  result[2] = 128;
  return result;
}
```

Good:

```cpp
// Good: Direct braced aggregate returns.
if (IsVertWritingCIDFont(cid_font)) {
  return {0, curpos};
}
return {curpos * horz_scale, 0};

// Good: Direct braced container returns.
if (src_span.empty())
  return {};
if (src_span.size() == 1)
  return {0, src_span[0], 128};
```
