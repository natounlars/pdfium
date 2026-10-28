---
name: pdfium/use-substr-for-string-slicing
description: When taking substrings or sub-views of ByteString, WideString, or their views, call Substr() instead of converting to span via .span().subspan()
rubric: readability
severity: nit
---

**Rule.** Prefer calling Substr() directly on ByteString, WideString,
ByteStringView, or WideStringView to obtain a substring or sub-view. Avoid
converting the string to a span (such as .span().subspan() or
.AsStringView().span().subspan()) when performing string slicing.

**Why.** PDFium's string and string view classes natively support Substr() for
sub-string and sub-view slicing. Converting to base::span and calling subspan()
is unnecessarily verbose, obscures string semantics, and breaks project
conventions.

## Examples

Bad:

```cpp
// Verbose conversion to span for string slicing:
const auto span = msg.AsStringView().span().subspan(startpos);
auto sub = str.span().subspan(start, count);
```

Good:

```cpp
// Idiomatic string slicing using Substr():
const auto view = msg.AsStringView().Substr(startpos);
auto sub = str.Substr(start, count);
```
