---
name: pdfium/prefer-span-slicing-over-pointer-arithmetic
description: When manipulating, indexing, or copying contiguous memory, use bounds-checked pdfium::span operations, direct indexing, and span algorithms instead of raw pointer arithmetic, .data() aliases, or C memory functions
rubric: safety
severity: blocking
---

**Rule.** Do not use raw pointer arithmetic (`ptr + offset`, `ptr++`, `ptr -
offset`, `data() + offset`), manual pointer traversal loops (`while (src
< end)`), intermediate raw pointer aliases from `.data()`, or unchecked
buffer indexing wrapped in `UNSAFE_BUFFERS(...)` to navigate, index, slice,
search, fill, or mutate contiguous memory buffers, strings, containers, or
spans. Instead:
- When accessing or mutating elements in a span or container, index directly into the span (`span[i]`) rather than extracting an intermediate raw pointer via `.data()`. Validate dynamic indices using `fxcrt::IndexInBounds()`.
- Use `pdfium::span` (or `base::span`) operations and slicing methods (`.subspan()`, `.first()`, `.last()`, `.Substr()`) to slice or navigate contiguous memory.
- When filling or zeroing a container, fixed-size array, or span (such as `std::vector`, `pdfium::span`, `DataVector`, or `std::array`), use safe range fill algorithms (`std::ranges::fill()`) instead of calling `FXSYS_memset()` or `memset()` on `.data()` and `.size()`.
- Use span and range algorithms (`std::ranges::fill()`, `fxcrt::spancpy()`, `fxcrt::spanmove()`, `fxcrt::spanpos()`, `fxcrt::Copy()`, `fxcrt::try_spancpy()`) instead of raw C memory functions (`memcpy()`, `memmove()`, `memset()`, `memchr()`, `FXSYS_memcpy()`, `FXSYS_memmove()`, `FXSYS_memset()`, `FXSYS_memchr()`).
- When copying into a destination span whose capacity is already validated or guaranteed, use `fxcrt::spancpy()` directly rather than calling `fxcrt::try_spancpy()` and discarding its boolean return value; use `try_spancpy()` for conditional copies without manual pre-checks.
- When passing a pointer to an offset within a buffer to external or legacy C-style APIs, obtain it safely via `pdfium::span(buffer).subspan(offset).data()` rather than pointer arithmetic on `.data()`. Reserve `.data()` strictly for C-style API boundaries.

**Why.** Raw pointer arithmetic, unchecked buffer indexing, manual pointer
traversal loops, intermediate raw pointer aliases, and C memory functions
(`memcpy`, `memmove`, `memset`, `memchr`) operate on unchecked raw pointers,
bypass `pdfium::span`'s built-in bounds checking, add redundant local state,
risk out-of-bounds memory corruption, trigger `-Wunsafe-buffer-usage`
diagnostics, and require manual `UNSAFE_BUFFERS(...)` annotations. Using
`pdfium::span` views with `.subspan()`, direct element indexing (`operator[]`),
validated bounds (`fxcrt::IndexInBounds`), and bounds-checked utilities
(`fxcrt::spancpy`, `fxcrt::spanmove`, `fxcrt::spanpos`, `std::ranges::fill`,
`fxcrt::Copy`) enforces compile-time or runtime
bounds assertions and guarantees memory safety while simplifying code.
Additionally, using `spancpy()` over `try_spancpy()` when capacity is already
verified avoids redundant runtime checks and ignored return values.

## Examples

Bad:

```cpp
// Bad: Intermediate raw pointer alias extracted via .data() for indexing:
FX_ARGB* pal = palette_span.data();
for (int i = 0; i < CFX_DIBBase::kPaletteSize; ++i) {
  pal[i] = ArgbEncode(a, r, g, b);
}

// Bad: memset/FXSYS_memset on raw buffer pointers and sizes:
FXSYS_memset(ref_buf_.data(), 0xff, ref_buf_.size());
memset(mask->GetWritableScanline(row).data() + dest_rect.left, alpha, dest_rect.Width());

// Bad: Raw pointer arithmetic, traversal loops, and C memory functions in UNSAFE_BUFFERS:
char* src = data_->string_;
char* end = UNSAFE_BUFFERS(data_->string_ + data_->data_length_);
while (src < end) {
  if (*src == ch_remove) break;
  UNSAFE_BUFFERS(++src);
}
FXSYS_memcpy(buf, file_contents_.data() + pos, bytes_to_copy);
uint8_t* next_out = UNSAFE_BUFFERS(decoded_buffer.data() + total_out);
```

Good:

```cpp
// Good: Index directly into the span:
for (int i = 0; i < CFX_DIBBase::kPaletteSize; ++i) {
  palette_span[i] = ArgbEncode(a, r, g, b);
}

// Good: Safe range fill algorithms without raw pointer or size extraction:
std::ranges::fill(ref_buf_, 0xff);
std::ranges::fill(mask->GetWritableScanline(row).subspan(dest_rect.left, dest_rect.Width()), alpha);

// Good: Bounds-checked span traversal, slicing, and span algorithms:
auto find_span = data_->span();
while (!find_span.empty() && find_span.front() != ch_remove) {
  find_span = find_span.subspan(1);
}
fxcrt::spancpy(UNSAFE_BUFFERS(pdfium::span(buf, size)), file_contents().subspan(pos, bytes_to_copy));

// Good: Checked subspan for C API pointer extraction:
uint8_t* next_out = pdfium::span(decoded_buffer).subspan(total_out).data();
```
