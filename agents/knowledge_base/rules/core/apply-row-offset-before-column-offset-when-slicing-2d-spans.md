---
name: pdfium/core/apply-row-offset-before-column-offset-when-slicing-2d-spans
description: When slicing a row-major 2D buffer or bitmap span using chained subspan calls, apply the row offset before the column offset
rubric: readability
severity: nit
---

**Rule.** When slicing a row-major 2D buffer (such as a bitmap or raster buffer)
using chained .subspan() calls, apply the row/vertical offset (such as y *
pitch) before the column/horizontal offset (such as x * bpp). Aligning subspan
ordering with physical memory layout improves code clarity and readability.

**Why.** In row-major 2D buffers, memory is contiguous across scanlines row by
row. Slicing by the vertical/row offset first and horizontal/column offset
second mirrors physical memory ordering and standard (y, x) 2D indexing
conventions.

## Examples

Bad:

```cpp
// Slicing horizontal/column offset before vertical/row offset:
dest_span = dest_span.subspan(dest_x_offset).subspan(dest_y_offset);
```

Good:

```cpp
// Slicing vertical/row offset before horizontal/column offset:
dest_span = dest_span.subspan(dest_y_offset).subspan(dest_x_offset);
```
