---
name: pdfium/avoid-redundant-size-alongside-spans
description: When working with spans or stream accessors, query .size() directly or pass sliced subspans rather than passing, storing, or calculating separate size parameters
rubric: readability
severity: should_fix
---

**Rule.** Do not accept, pass, store, or manually calculate separate size,
length, or count variables alongside a `pdfium::span` (or `base::span`), and do
not call legacy size getters (such as `GetSize()`) separately alongside span
accessors like `CPDF_StreamAcc::GetSpan()`. In functions operating on spans,
query `.size()` or `.empty()` directly on the span for bounds checks, resizing,
or allocations instead of accepting a redundant size parameter. At call sites,
pass an appropriately bounded subspan (via `.first()`, `.last()`, or
`.subspan()`) rather than passing both a buffer span and a separate length
argument. When interfacing with APIs that require separate pointer and remaining
size parameters, create a `subspan()` first and derive both `.data()` and
`.size()` from it. When querying objects with a span accessor, cache the span in
a local variable once and reuse it.

**Why.** A `pdfium::span` inherently encapsulates both the data buffer pointer
and its element extent as a single source of truth. Passing, storing, or
computing separate size or length variables alongside spans duplicates offset
arithmetic, clutters function signatures, and risks caller-callee length
divergence or out-of-bounds access. Similarly, calling legacy `GetSize()`
alongside `GetSpan()` performs redundant accessor lookups and risks operating on
inconsistent bounds. Slicing subspans upfront and querying `.size()` directly
guarantees safety, cleaner signatures, and idiomatic span usage.

## Examples

Bad:

```cpp
// Redundant size parameter alongside span
void FillPalette(pdfium::span<const FX_ARGB> palette, size_t palette_size) {
  palette_.resize(palette_size);
}

// Passing buffer span and separate length argument
size_t FuseSurrogates(pdfium::span<wchar_t> s, size_t length);
...
length = FuseSurrogates(buf, length);

// Independent remaining size calculation and pointer subspan
size_t available_out = decoded_buffer.size() - total_out;
uint8_t* next_out = pdfium::span(decoded_buffer).subspan(total_out).data();

// Calling legacy GetSize() alongside GetSpan()
const auto stream_data_size = stream_acc->GetSize();
if (buffer.empty() || buffer.size() < stream_data_size) {
  return stream_data_size;
}
fxcrt::spancpy(buffer, stream_acc->GetSpan());
return stream_data_size;
```

Good:

```cpp
// Callee queries .size() directly from the span
void FillPalette(pdfium::span<const FX_ARGB> palette) {
  palette_.resize(palette.size());
}

// Pass sliced subspan instead of separate length
size_t FuseSurrogates(pdfium::span<wchar_t> s);
...
length = FuseSurrogates(buf.first(length));

// Derive both size and pointer from a single subspan
auto output_span = pdfium::span(decoded_buffer).subspan(total_out);
size_t available_out = output_span.size();
uint8_t* next_out = output_span.data();

// Cache span locally and query .size()
pdfium::span<const uint8_t> stream_data = stream_acc->GetSpan();
if (buffer.empty() || buffer.size() < stream_data.size()) {
  return stream_data.size();
}
fxcrt::spancpy(buffer, stream_data);
return stream_data.size();
```
