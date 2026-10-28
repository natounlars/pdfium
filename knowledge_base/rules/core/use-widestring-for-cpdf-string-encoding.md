---
name: pdfium/core/use-widestring-for-cpdf-string-encoding
description: When creating or setting a CPDF_String from Unicode text or FPDF_WIDESTRING, pass WideString or WideStringView directly instead of UTF-8 ByteString
rubric: correctness
severity: should_fix
---

**Rule.** When constructing a CPDF_String or setting a PDF dictionary or array
entry with SetNewFor<CPDF_String> from Unicode text (such as an FPDF_WIDESTRING
parameter), pass WideString or WideStringView directly. Do not convert Unicode
text to a UTF-8 ByteString before creating the CPDF_String.

**Why.** Under ISO 32000, PDF text strings must be encoded in PDFDocEncoding or
UTF-16BE. Constructing CPDF_String with a WideString or WideStringView
automatically invokes PDF_EncodeText() to apply the correct encoding and
UTF-16BE byte order mark (BOM), whereas passing a UTF-8 ByteString writes raw,
non-compliant UTF-8 bytes into the PDF object.

## Examples

Bad:

```cpp
// Converting Unicode text to UTF-8 ByteString writes non-compliant raw bytes into PDF objects.
ByteString byte_string = UNSAFE_BUFFERS(ByteStringFromFPDFWideString(value));
file_spec_dict->SetNewFor<CPDF_String>("Desc", byte_string);
```

Good:

```cpp
// Passing WideStringView invokes PDF_EncodeText() to apply PDFDocEncoding or UTF-16BE.
WideString wide_string = UNSAFE_BUFFERS(WideStringFromFPDFWideString(value));
file_spec_dict->SetNewFor<CPDF_String>("Desc", wide_string.AsStringView());
```
