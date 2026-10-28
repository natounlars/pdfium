---
name: pdfium/core/retrieve-harfbuzz-blob-length-via-get-data
description: When retrieving the buffer pointer and length from a HarfBuzz blob, pass the length variable address to hb_blob_get_data instead of calling hb_blob_get_length separately
rubric: readability
severity: nit
---

**Rule.** When retrieving the data buffer pointer and size from a HarfBuzz blob
(`hb_blob_t`), pass the address of an `unsigned int` length variable directly to
`hb_blob_get_data(blob, &length)`. Avoid calling `hb_blob_get_data(blob,
nullptr)` followed by a separate `hb_blob_get_length(blob)` call.

**Why.** `hb_blob_get_data()` accepts an optional length pointer parameter to
return the blob size alongside the data pointer in a single call, avoiding an
unnecessary separate call to `hb_blob_get_length()`.

## Examples

Bad:

```cpp
const char* out_data = hb_blob_get_data(subset_blob.get(), nullptr);
unsigned int out_len = hb_blob_get_length(subset_blob.get());
```

Good:

```cpp
unsigned int out_len = 0;
const char* out_data = hb_blob_get_data(subset_blob.get(), &out_len);
```
