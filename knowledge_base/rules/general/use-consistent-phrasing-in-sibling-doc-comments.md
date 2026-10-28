---
name: pdfium/use-consistent-phrasing-in-sibling-doc-comments
description: When documenting related or sibling interface methods and callbacks, use parallel phrasing and sentence structure so shared contracts and differences are immediately clear
rubric: readability
severity: nit
---

**Rule.** When writing or updating documentation comments for sibling or related
interface methods, delegate callbacks, or method families, use consistent
phrasing, terminology, and sentence structure across them. Structure parallel
comments with matching subject-verb clauses so that common behavior is described
identically and differences in scope, parameters, or contracts stand out
clearly.

**Why.** Inconsistent or divergent phrasing across sibling method doc comments
increases cognitive load for readers and implementers. Parallel sentence
structure makes shared contracts obvious and highlights key differences (such as
buffer dimensions, row-by-row vs. full-image coverage, or lifecycle stages) at a
glance.

## Examples

Bad:

```cpp
// Called by `PngDecoder` to ask where to write decoded BGRA/8 pixels.
// Implementation should return a span to the buffer where the pixels
// of the decoded image can be written to.
virtual pdfium::span<uint8_t> PngAskImageBuf() = 0;

// Called by `PngDecoder` when decoding scanline by scanline.
// Returns a destination span for a single row of pixels.
virtual pdfium::span<uint8_t> PngAskScanlineBuf(int line) = 0;
```

Good:

```cpp
// Called by `PngDecoder` to ask where to write decoded BGRA/8 pixels.
// Implementation should return a span to the buffer where decoder can write
// all the decoded pixels (i.e. covering all rows/lines of the image).
virtual pdfium::span<uint8_t> PngAskImageBuf() = 0;

// Called by `PngDecoder` to ask where to write decoded BGRA/8 pixels.
// Implementation should return a span to the buffer where decoder can write
// decoded pixels for the given scanline `line`.
virtual pdfium::span<uint8_t> PngAskScanlineBuf(int line) = 0;
```
