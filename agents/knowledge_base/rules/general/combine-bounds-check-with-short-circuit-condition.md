---
name: pdfium/combine-bounds-check-with-short-circuit-condition
description: When checking container or span bounds before inspecting indexed elements where out-of-bounds and non-matching cases share the same exit, combine checks with short-circuit &&
rubric: readability
severity: nit
---

**Rule.** When checking whether an index or offset is within container or span
bounds prior to inspecting the element (e.g., `if (pos >= size) return ...; if
(data[pos] == target) ...`), combine the bounds check and element inspection
into a single short-circuiting condition (e.g., `if (pos < size && data[pos] ==
target)`) when both out-of-bounds and non-matching cases share the same exit
path or fallback return value.

**Why.** Splitting bounds checking and element inspection across separate
early-return `if` blocks duplicates exit paths and adds unnecessary branching
when both the out-of-bounds case and the non-matching case proceed to the same
fallback logic. Combining them with short-circuit `&&` simplifies control flow
and keeps the inspection concise.

## Examples

Bad:

```cpp
if (cur_position >= data.size()) {
  return GetSubspan(start_position);
}

if (data[cur_position] == '>') {
  ++cur_position;
}
return GetSubspan(start_position);
```

Good:

```cpp
if (cur_position < data.size() && data[cur_position] == '>') {
  ++cur_position;
}
return GetSubspan(start_position);
```
