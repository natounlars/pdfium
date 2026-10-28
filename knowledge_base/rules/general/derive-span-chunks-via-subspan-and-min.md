---
name: pdfium/derive-span-chunks-via-subspan-and-min
description: When chunking a span into fixed-size blocks or scan lines, derive chunk sizes using std::min and subspan rather than manual modulo or row-count arithmetic
rubric: readability
severity: nit
---

**Rule.** When iterating through or chunking a span (such as processing image
scan lines or fixed-size data blocks), derive each chunk's bounds using
`data_span.first(std::min(chunk_size, data_span.size()))` and advance with
`subspan()`. Avoid calculating total chunk counts, remainder offsets, or
last-iteration sizes using manual division, modulo (`%`), and ternary
arithmetic.

**Why.** Deriving chunk bounds progressively using `std::min` and `subspan()`
naturally handles variable or trailing remainder chunks without error-prone
modulo arithmetic, separate row-count formulas, or conditional index math for
the final iteration.

## Examples

Bad:

```cpp
const size_t row_count = (data_span.size() + row_size - 1) / row_size;
const size_t last_row_size = data_span.size() % row_size;
for (size_t row = 0; row < row_count; row++) {
  uint8_t* scan_line = data_span.subspan(row * row_size).data();
  size_t scan_line_size = row + 1 < row_count ? row_size : last_row_size;
  TIFF_PredictLine(scan_line, scan_line_size, ...);
}
```

Good:

```cpp
while (!data_span.empty()) {
  auto row_span = data_span.first(std::min<size_t>(row_size, data_span.size()));
  TIFF_PredictLine(row_span, ...);
  data_span = data_span.subspan(row_span.size());
}
```
