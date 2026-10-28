---
name: pdfium/match-result-struct-names-to-function-names
description: When defining dedicated return or result structs for a function, name the struct to match the producing function name rather than using generic names
rubric: readability
severity: nit
---

**Rule.** When defining a dedicated return or result struct for a specific
function or API, name the struct to match the function's name (including any
subsystem prefix, e.g. `PDFDataDecodeResult` for `PDF_DataDecode()`). Avoid
generic, truncated, or unprefixed struct names that obscure which function
produces the result.

**Why.** Matching the result struct name to its producing function clarifies API
contracts, avoids ambiguous or conflicting type names in shared headers, and
maintains consistent naming across callers and implementations.

## Examples

Bad:

```cpp
// Bad: Truncated or generic struct name obscures which function produces it.
struct DataDecodeResult {
  DataVector<uint8_t> data;
  FX_FILESIZE src_size = 0;
};

std::optional<DataDecodeResult> PDF_DataDecode(
    pdfium::span<const uint8_t> src_span);
```

Good:

```cpp
// Good: Struct name matches the producing function name.
struct PDFDataDecodeResult {
  DataVector<uint8_t> data;
  FX_FILESIZE src_size = 0;
};

std::optional<PDFDataDecodeResult> PDF_DataDecode(
    pdfium::span<const uint8_t> src_span);
```
