---
name: pdfium/factor-repeated-offset-reads-into-helpers
description: When reading data records or tables at variable file or stream offsets, factor bounds validation, buffer allocation, and seek/read operations into a common helper function
rubric: design
severity: should_fix
---

**Rule.** Factor repeated file or stream offset validation, buffer allocation,
and seek/read sequences into a common helper function (e.g. returning
std::optional<FixedSizeDataVector<uint8_t>> or DataVector<uint8_t>) rather than
duplicating seek, read, and safe bounds-checking boilerplate across multiple
parsing call sites.

**Why.** Duplicating file seek/read operations, buffer allocation, and
bounds-checking calculations across multiple chunk or table parsers inflates
code size, clutters parsing logic, and risks inconsistent validation and error
handling across call sites.

## Examples

Bad:

```cpp
// Repeated across multiple table parsers:
FX_SAFE_FILESIZE safe_os2_end = os2_loc->offset;
safe_os2_end += os2_loc->size;
if (safe_os2_end.IsValid() && safe_os2_end.ValueOrDie() <= filesize) {
  auto os2_data = FixedSizeDataVector<uint8_t>::Uninit(os2_loc->size);
  if (fseek(pFile, os2_loc->offset, SEEK_SET) >= 0 &&
      fxcrt::spanread(os2_data.span(), pFile).size() == os2_loc->size) {
    codepages = GetCodePageRangeFromOS2(os2_data.span());
  }
}
```

Good:

```cpp
// Extracted into a shared helper:
std::optional<FixedSizeDataVector<uint8_t>> os2_data =
    DataVectorAtLocation(pFile, filesize, *os2_loc);
if (os2_data) {
  codepages = GetCodePageRangeFromOS2(os2_data->span());
}
```
