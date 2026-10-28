---
name: pdfium/fpdfsdk/support-single-digit-xy-pdf-version-format
description: When parsing or validating PDF version strings from file headers or catalog dictionaries, support general single-digit 'X.Y' formats without restricting major versions to 1
rubric: correctness
severity: should_fix
---

**Rule.** When parsing or validating PDF version strings (such as from a file
header `%PDF-X.Y` or document catalog `/Version`), do not restrict the major
version to `1.x` or minor versions to `0`–`7`. Support general single-digit
`X.Y` major and minor versions (computing the version integer as `major * 10 +
minor`) to accommodate PDF 2.0 and future specification versions.

**Why.** The PDF specification includes PDF 2.0 and may introduce future major
versions. Restricting version checks to `1.x` or hardcoding minor version ranges
causes PDFium to reject or misreport valid PDF 2.0+ documents.

## Examples

Bad:

```cpp
// Restricting version parsing to "1.x" rejects PDF 2.0+ documents.
if (version.GetLength() >= 3 && version[0] == '1' && version[1] == '.') {
  int minor = version[2] - '0';
  if (minor >= 0 && minor <= 7) {
    *fileVersion = 10 + minor;
  }
}
```

Good:

```cpp
// Check for valid single-digit PDF version format "X.Y".
const bool has_valid_length = version.GetLength() == 3;
const bool has_valid_format =
    has_valid_length && FXSYS_IsDecimalDigit(version[0]) &&
    version[1] == '.' && FXSYS_IsDecimalDigit(version[2]);
if (has_valid_format) {
  const int major = FXSYS_DecimalCharToInt(version[0]);
  const int minor = FXSYS_DecimalCharToInt(version[2]);
  *fileVersion = major * 10 + minor;
}
```
