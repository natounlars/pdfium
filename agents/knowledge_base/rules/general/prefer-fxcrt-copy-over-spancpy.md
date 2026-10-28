---
name: pdfium/prefer-fxcrt-copy-over-spancpy
description: When copying data into buffers or spans, prefer fxcrt::Copy(src, dst) over spancpy and omit redundant destination slicing like .first()
rubric: readability
severity: should_fix
---

**Rule.** Prefer `fxcrt::Copy(src, dst)` over `fxcrt::spancpy(dst, src)` when
copying data into destination buffers, spans, containers, or fixed-size raw
arrays, unless the returned unwritten remainder subspan from `spancpy` is
actively needed for chained sequential writes. Pass destination spans directly
without redundant slicing (such as calling `.first()` or `.subspan()` to match
the source length) and without unnecessary `pdfium::make_span()` wrapping;
`fxcrt::Copy()`, `fxcrt::spancpy()`, `fxcrt::spanmove()`, and
`fxcrt::try_spancpy()` determine copy length from the source range and
automatically validate destination capacity.

**Why.** `fxcrt::Copy(src, dst)` preserves intuitive source-then-destination
parameter ordering, accepts containers, spans, and raw arrays directly, and
automatically enforces bounds checks (`CHECK_GE(dst.size(), src.size())`). In
contrast, `fxcrt::spancpy(dst, src)` uses inverted destination-first parameter
ordering and requires span arguments; calling it for standalone copies discards
its returned remainder subspan, invites argument inversion bugs, and adds
unnecessary wrapping. Furthermore, slicing destination spans with `.first()`
duplicates source size expressions and clutters call sites because span copy
utilities already determine the copied element count from the source range.

## Examples

Bad:

```cpp
// Bad: Discards returned remainder subspan, inverts argument order, and adds slicing/wrapping boilerplate.
fxcrt::spancpy(dest_span.first(byte_size), src_span.first(byte_size));
fxcrt::spancpy(dest_span, pdfium::make_span(iv));

// Bad: Redundantly slicing destination to match source size in fxcrt::Copy or spanmove.
fxcrt::Copy(src_span.first(byte_size), dest_span.first(byte_size));
fxcrt::spanmove(dest_span.first(count), src_span.first(count));
```

Good:

```cpp
// Good: Standard source-to-destination argument order with direct span/container passing.
fxcrt::Copy(src_span.first(byte_size), dest_span);
fxcrt::Copy(iv, dest_span);

// Good: Pass unsliced destination span directly; source controls copy length.
fxcrt::spanmove(dest_span, src_span.first(count));
```
