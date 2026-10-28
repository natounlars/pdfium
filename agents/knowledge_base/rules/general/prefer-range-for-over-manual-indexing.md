---
name: pdfium/prefer-range-for-over-manual-indexing
description: When iterating containers, arrays, or spans/subspans, prefer range-based for loops over manual index or while-consumption loops, using C++20 init-statements when auxiliary indexing is needed
rubric: readability
severity: should_fix
---

**Rule.** When iterating sequentially over elements of a container,
`pdfium::span`, array, active prefix (e.g., `.first(count)`), or sub-range
(e.g., `.subspan(offset)`), prefer range-based `for` loops over manual
index-based loops (`for (size_t i = 0; ...)`), external index tracking, or
repeated single-element consumption loops (`while (!span.empty()) { ... span =
span.subspan(1); }`).

Bind elements by `const auto&` for non-trivial read-only types, by value for cheap scalar types, or by `auto&` when mutating elements in place. Avoid passing separate count/size parameters when a span or container parameter already encapsulates element count.

When an explicit index counter is required (such as for parallel container access or position tracking), use a C++20 range-based `for` loop with an init-statement (e.g., `for (size_t i = 0; const auto& item : items) { ... ++i; }`) instead of maintaining an un-scoped external variable or falling back to raw subscript indexing. For delimited sequences or formatting requiring special first-element handling, process the initial element upfront and iterate over `.subspan(1u)` rather than checking loop indices (e.g., `i != size - 1`) on every iteration. Use index-based loops only when the loop counter is modified non-sequentially, strided across multiple elements, or when non-sequential traversal is required.

**Why.** Range-based `for` loops directly express traversal intent, eliminate
subscript boilerplate (`container[i]`), avoid slice-and-reassign while-loop
boilerplate, remove redundant per-iteration branch checks for delimiters, and
prevent off-by-one or out-of-bounds indexing hazards. C++20 range-for
init-statements keep auxiliary induction variables cleanly scoped to the loop
while preserving range bounds safety.

## Examples

Bad:

```cpp
// Bad: Manual index loops over containers or spans when index is only used for element access
for (size_t i = 0; i < segments.size(); ++i) {
  char_count += font->CountChar(segments[i].AsStringView());
}
for (size_t i = 0; i < buffer.size(); ++i) {
  buffer[i] = next_generator.Generate();
}

// Bad: External index tracking or manual indexed loops for auxiliary counting
for (size_t i = 0; i < lines.size(); ++i) {
  CODES[i].codelen = lines[i].PREFLEN;
}

// Bad: Manual prefix indexing, while-consumption loops, and per-iteration delimiter checks
for (size_t i = 0; i < num_chars; ++i) {
  *pBuffer << ans[i];
}
while (!span.empty()) {
  Process(span.front());
  span = span.subspan(1);
}
for (size_t i = 0; i < items.size(); ++i) {
  buffer << items[i];
  if (i != items.size() - 1) {
    buffer << ", ";
  }
}
```

Good:

```cpp
// Good: Direct range-based for loops binding elements cleanly (const auto& or auto&)
for (const auto& segment : segments) {
  char_count += font->CountChar(segment.AsStringView());
}
for (uint32_t& val : buffer) {
  val = next_generator.Generate();
}

// Good: Range-for with C++20 init-statement for scoped auxiliary indexing
for (size_t i = 0; const auto& line : lines) {
  CODES[i].codelen = line.PREFLEN;
  ++i;
}

// Good: Range-for over span slices (.first, .subspan) and upfront first-element handling
for (char c : pdfium::span(ans).first(num_chars)) {
  *pBuffer << c;
}
for (const auto& item : span) {
  Process(item);
}
auto items_span = pdfium::span(items);
buffer << items_span.front();
for (const auto& item : items_span.subspan(1)) {
  buffer << ", " << item;
}
```
