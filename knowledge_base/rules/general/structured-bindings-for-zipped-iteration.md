---
name: pdfium/structured-bindings-for-zipped-iteration
description: When traversing two or three spans or containers in parallel, use fxcrt::Zip() with structured bindings instead of manual index loops or .first/.second indexing
rubric: readability
severity: should_fix
---

**Rule.** When iterating over two or three spans, arrays, or containers in
parallel, use fxcrt::Zip() (or base::Zip() / std::views::zip()) in a range-based
for loop instead of manual index-based loops. Decompose elements in the loop
header using structured bindings (e.g., for (auto [src, dest] : fxcrt::Zip(a,
b))) rather than indexing via .first and .second.

**Why.** fxcrt::Zip() eliminates manual index calculations and redundant
per-iteration bounds checks across parallel containers while clearly expressing
lockstep traversal intent. Structured bindings give meaningful domain names
directly to each element in the loop header and avoid awkward .first/.second
member access.

## Examples

Bad:

```cpp
// Bad: manual index calculations across parallel spans
for (size_t i = 0; i < src_span.size(); ++i) {
  dest_span[i] = ~src_span[i];
}

// Bad: accessing zipped elements via .first and .second
for (auto it : fxcrt::Zip(src_span, dest_span)) {
  it.second.blue = it.first.blue;
}
```

Good:

```cpp
// Good: parallel range traversal with fxcrt::Zip() and structured bindings
for (auto [src, dest] : fxcrt::Zip(src_span, dest_span)) {
  dest = ~src;
}

for (auto [input, output] : fxcrt::Zip(src_span, dest_span)) {
  output.blue = input.blue;
}
```
