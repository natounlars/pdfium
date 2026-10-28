---
name: pdfium/use-fx-utf16encode-to-convert-widestring-to-utf16
description: When converting WideString or WideStringView to UTF-16 or char16_t buffers, use FX_UTF16Encode instead of directly copying wchar_t characters
rubric: correctness
severity: should_fix
---

**Rule.** Do not directly copy or cast characters from `WideString` or
`WideStringView` into UTF-16 buffers (`std::u16string`, `char16_t*`, or ICU
`UChar*`), because `WideString` stores `wchar_t` which is 32-bit (UTF-32) on
non-Windows platforms. Use `FX_UTF16Encode()` to convert a `WideStringView` to
`std::u16string`.

**Why.** In PDFium, `WideString` contains `wchar_t` elements, which are 16-bit
on Windows but 32-bit on POSIX systems (Linux, macOS, Android). Directly copying
or indexing `wchar_t` into 16-bit character buffers assumes Windows layout,
failing to encode surrogate pairs or truncating 32-bit code points on POSIX
platforms.

## Examples

Bad:

```cpp
utf16_text_.resize(paragraph_text.GetLength());
std::ranges::copy(paragraph_text, utf16_text_.begin());
```

Good:

```cpp
utf16_text_ = FX_UTF16Encode(paragraph_text.AsStringView());
```
