---
name: pdfium/slice-spans-to-target-count-on-initialization
description: When processing a known element count from a buffer or span, slice with .first(count) upon span initialization rather than in loop headers
rubric: readability
severity: should_fix
---

**Rule.** When processing a prefix or known number of elements from a span (or
reinterpreted span), apply `.first(count)` or `.subspan(0, count)` upfront upon
span initialization rather than slicing within loop conditions or downstream
access sites. Iterate over the bounded span directly.

**Why.** Bounding spans upon initialization enforces size validation and bounds
safety upfront before executing algorithms. It also simplifies range-based `for`
loops and downstream access sites by eliminating repeated slicing calls and
mutable offset tracking in loop headers.

## Examples

Bad:

```cpp
auto dst_span =
    fxcrt::reinterpret_span<FX_RGB_STRUCT<uint8_t>>(dest_buf);
const auto src_span =
    fxcrt::reinterpret_span<const FX_RGB_STRUCT<uint8_t>>(src_buf);

if (dst_span.data() == src_span.data()) {
  for (auto& pix : dst_span.first(count)) {
    std::swap(pix.red, pix.blue);
  }
  return;
}

for (const auto& src_pix : src_span.first(count)) {
  // Process elements...
}
```

Good:

```cpp
auto dst_span =
    fxcrt::reinterpret_span<FX_RGB_STRUCT<uint8_t>>(dest_buf).first(count);
const auto src_span =
    fxcrt::reinterpret_span<const FX_RGB_STRUCT<uint8_t>>(src_buf).first(count);

if (dst_span.data() == src_span.data()) {
  for (auto& pix : dst_span) {
    std::swap(pix.red, pix.blue);
  }
  return;
}

for (const auto& src_pix : src_span) {
  // Process elements...
}
```
