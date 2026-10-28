---
name: pdfium/public/distinguish-raw-vs-decoded-stream-data-apis
description: When declaring public C APIs retrieving PDF stream data, name functions returning decompressed payloads 'Decoded' and reserve 'Raw' for unfiltered bytes
rubric: readability
severity: should_fix
---

**Rule.** In public C APIs (public/*.h) and their implementations (fpdfsdk/),
distinguish between raw and decoded stream data in function names and
documentation comments. Name functions returning decompressed or filtered stream
payloads with 'Decoded' (e.g. FPDFImageObj_GetImageDataDecoded,
FPDFPage_GetDecodedThumbnailData) and reserve 'Raw' (e.g.
FPDFImageObj_GetImageDataRaw, FPDFPage_GetRawThumbnailData) strictly for
unprocessed stream bytes as stored directly in the PDF.

**Why.** In PDF stream objects, raw data refers to the exact bytes stored in the
document before stream filters (such as FlateDecode or DCTDecode) are applied,
whereas decoded data represents the decompressed payload. Naming an API that
applies stream filters with a 'Raw' suffix misleads external embedders and
violates PDFium's public API naming conventions.

## Examples

Bad:

```cpp
// Get ICC profile raw data of |image_object|.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetIccProfileDataRaw(FPDF_PAGEOBJECT image_object,
                                  FPDF_PAGE page,
                                  uint8_t* buffer,
                                  size_t buflen,
                                  size_t* out_buflen);
```

Good:

```cpp
// Get ICC profile decoded data of |image_object|.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetIccProfileDataDecoded(FPDF_PAGEOBJECT image_object,
                                      FPDF_PAGE page,
                                      uint8_t* buffer,
                                      size_t buflen,
                                      size_t* out_buflen);
```
