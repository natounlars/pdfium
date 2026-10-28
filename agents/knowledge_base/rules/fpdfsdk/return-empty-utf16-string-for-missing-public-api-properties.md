---
name: pdfium/fpdfsdk/return-empty-utf16-string-for-missing-public-api-properties
description: When implementing public FPDF string getters, return empty UTF-16 strings via Utf16EncodeMaybeCopyAndReturnLength rather than 0 for empty or missing properties
rubric: correctness
severity: should_fix
---

**Rule.** In public FPDF C API string getters (`FPDF_*`), do not return 0 when a
string property is empty or when an optional stream or dictionary entry is
absent on a valid object. Return an empty UTF-16 string (2 bytes representing
`L'\0'`) via `Utf16EncodeMaybeCopyAndReturnLength()`, reserving return value 0
exclusively for invalid input parameters or unrecoverable error conditions.

**Why.** Returning 0 conflates an empty or absent string with an error condition
(such as an invalid handle) and prevents callers from retrieving the standard
2-byte UTF-16LE null terminator. `Utf16EncodeMaybeCopyAndReturnLength()` handles
empty strings by returning 2 bytes and writing `L'\0'` when the output buffer
allows.

## Examples

Bad:

```cpp
// Bad: Returning 0 for empty string property conflates with error condition.
WideString language = catalog->GetUnicodeTextFor("Lang");
if (language.IsEmpty()) {
  return 0;
}
return Utf16EncodeMaybeCopyAndReturnLength(
    language, UNSAFE_BUFFERS(SpanFromFPDFApiArgs(buffer, buflen)));

// Bad: Returning 0 when optional stream is absent on valid object.
RetainPtr<const CPDF_Stream> stream = spec.GetFileStream();
if (!stream) {
  return 0;
}
```

Good:

```cpp
// Good: Pass WideString directly; returns 2 bytes (L'\0') if empty.
return Utf16EncodeMaybeCopyAndReturnLength(
    catalog->GetUnicodeTextFor("Lang"),
    UNSAFE_BUFFERS(SpanFromFPDFApiArgs(buffer, buflen)));

// Good: Return empty UTF-16 string (2 bytes) when optional stream is missing.
RetainPtr<const CPDF_Stream> stream = spec.GetFileStream();
if (!stream) {
  return Utf16EncodeMaybeCopyAndReturnLength(
      WideString(), UNSAFE_BUFFERS(SpanFromFPDFApiArgs(buffer, buflen)));
}
```
