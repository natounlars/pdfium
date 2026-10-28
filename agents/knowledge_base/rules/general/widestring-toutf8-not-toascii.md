---
name: pdfium/widestring-toutf8-not-toascii
description: When converting WideString to ByteString for string processing or numeric parsing, use ToUTF8() instead of ToASCII() to prevent character aliasing.
rubric: testing
severity: should_fix
---

**Rule.** Do not use `WideString::ToASCII()` when converting user-supplied or
arbitrary `WideString` values to `ByteString` for string processing or numeric
parsing. Use `WideString::ToUTF8()` instead to prevent non-ASCII Unicode
characters from aliasing into ASCII digits or punctuation.

**Why.** `WideString::ToASCII()` unconditionally masks each `wchar_t` code unit
with `0x7f` without validating ASCII boundaries. Non-ASCII Unicode characters
thus alias into ASCII digits or characters, corrupting text and producing
erroneous numeric parsing.

## Examples

Bad:

```cpp
double dEventValue = atof(pEvent->Value().ToASCII().c_str());
```

Good:

```cpp
double dEventValue = atof(pEvent->Value().ToUTF8().c_str());
```
