---
name: pdfium/bounds-check-string-and-span-indexing-loops
description: When traversing ByteString, WideString, their views, or spans by index, include an explicit length bounds check instead of relying on a NUL terminator
rubric: correctness
severity: should_fix
---

**Rule.** When iterating over `ByteString`, `WideString`, `ByteStringView`,
`WideStringView`, or `pdfium::span` using an index variable in a loop (such as
`while` or `for`), always include an explicit bounds check against
`.GetLength()` or `.size()` in the loop condition. Do not rely on encountering a
trailing NUL (`'\0'`) terminator to exit the loop, as checked indexing will
trigger a `CHECK` failure or out-of-bounds crash if the input consists entirely
of matching characters.

**Why.** Raw C-string pointer traversal can safely stop on a trailing NUL
terminator (e.g. `while (IsWhitespace(p[i]))`), but PDFium string and span
containers enforce strict bounds checks on `operator[]`. If the string contains
only matching characters (such as all whitespace or digits) or is empty,
indexing past the end causes an immediate `CHECK` crash.

## Examples

Bad:

```cpp
size_t u = 0;
while (IsWhitespace(bsUnitspan[u])) {
  ++u;
}
```

Good:

```cpp
size_t u = 0;
while (u < bsUnitspan.GetLength() && IsWhitespace(bsUnitspan[u])) {
  ++u;
}
```
