---
name: pdfium/scope-getbuffer-span-before-releasebuffer
description: When using an explicit block to bound a ByteString or WideString GetBuffer() span lifetime before calling ReleaseBuffer(), enclose only the buffer span
rubric: safety
severity: nit
---

**Rule.** When using an explicit scope block `{ ... }` to ensure a
`pdfium::span` obtained from `ByteString::GetBuffer()` or
`WideString::GetBuffer()` expires before calling `ReleaseBuffer()`, declare only
the destination buffer span inside the scope block. Declare unrelated source
spans, views, and independent variables outside the block, and document the
scope's intent with `// Span's lifetime must end before ReleaseBuffer() below.`

**Why.** Calling `ReleaseBuffer()` modifies the string and invalidates any
active span returned by `GetBuffer()`, requiring that buffer span to expire
before `ReleaseBuffer()` is called. Enclosing unrelated source spans or
variables inside the temporary scope confuses which object is bound by the
lifetime restriction and unnecessarily constrains the scope of independent data.

## Examples

Bad:

```cpp
size_t count = 0;
{
  // Span's lifetime must end before ReleaseBuffer() below.
  pdfium::span<wchar_t> buf = dest_str.GetBuffer(max_len);
  pdfium::span<const wchar_t> src = src_str.span();
  while (src_idx < max_len) {
    wchar_t ch = src[src_idx++];
    if (ch == L',') {
      break;
    }
    buf[count++] = ch;
  }
}
dest_str.ReleaseBuffer(count);
```

Good:

```cpp
size_t count = 0;
pdfium::span<const wchar_t> src = src_str.span();
{
  // Span's lifetime must end before ReleaseBuffer() below.
  pdfium::span<wchar_t> buf = dest_str.GetBuffer(max_len);
  while (src_idx < max_len) {
    wchar_t ch = src[src_idx++];
    if (ch == L',') {
      break;
    }
    buf[count++] = ch;
  }
}
dest_str.ReleaseBuffer(count);
```
