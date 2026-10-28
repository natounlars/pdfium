---
name: pdfium/clamp-count-when-calling-string-last
description: When retrieving trailing characters using Last(count) on ByteString, WideString, or string views, clamp count with std::min to avoid empty results on short strings
rubric: correctness
severity: should_fix
---

**Rule.** When calling `Last(count)` on `ByteString`, `WideString`,
`ByteStringView`, or `WideStringView` to extract up to N trailing characters,
clamp `count` with `std::min(str.GetLength(), N)`. Do not pass an unclamped
count that may exceed the string's length, because `Last(count)` delegates to
`Substr(GetLength() - count, count)` and returns an empty string or view when
`count > GetLength()` due to unsigned underflow.

**Why.** In PDFium's string and string view classes, `Last(count)` calculates
the start offset as `GetLength() - count`. When `count` exceeds `GetLength()`,
unsigned integer underflow produces an out-of-bounds offset, causing `Substr()`
to return an empty string or view rather than clamping to the available
characters.

## Examples

Bad:

```cpp
char buf[256] = {};
fxcrt::spancpy(pdfium::span(buf), font_path.Last(256).span());
```

Good:

```cpp
char buf[256] = {};
size_t path_char_count = std::min(font_path.GetLength(), std::size(buf));
fxcrt::spancpy(pdfium::span(buf), font_path.Last(path_char_count).span());
```
