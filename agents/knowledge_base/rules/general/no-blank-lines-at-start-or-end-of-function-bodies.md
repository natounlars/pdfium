---
name: pdfium/no-blank-lines-at-start-or-end-of-function-bodies
description: When defining functions or code blocks, do not place blank lines immediately after the opening brace or before the closing brace
rubric: readability
severity: nit
---

**Rule.** Do not place blank lines at the start or end of a function body or
code block (immediately after the opening `{` or immediately before the closing
`}`). Minimize vertical whitespace within function bodies and avoid unnecessary
empty lines.

**Why.** Blank lines at the beginning or end of a function body or compound
statement do not improve readability and add needless vertical sprawl. The
Google C++ Style Guide and Chromium coding standards require minimizing vertical
whitespace.

## Examples

Bad:

```cpp
RetainPtr<CPDF_Array> CreateWidthsArray(
    CPDF_Document* doc,
    const std::map<uint32_t, uint32_t>& widths) {

  auto widths_array = doc->NewIndirect<CPDF_Array>();
  for (const auto& [code, width] : widths) {
    widths_array->AppendNew<CPDF_Number>(static_cast<int>(width));
  }

  return widths_array;

}
```

Good:

```cpp
RetainPtr<CPDF_Array> CreateWidthsArray(
    CPDF_Document* doc,
    const std::map<uint32_t, uint32_t>& widths) {
  auto widths_array = doc->NewIndirect<CPDF_Array>();
  for (const auto& [code, width] : widths) {
    widths_array->AppendNew<CPDF_Number>(static_cast<int>(width));
  }
  return widths_array;
}
```
