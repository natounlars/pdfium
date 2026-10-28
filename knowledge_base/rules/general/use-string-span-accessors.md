---
name: pdfium/use-string-span-accessors
description: When converting ByteString, WideString, or string views to a span, use built-in .span() or .unsigned_span() instead of manual pointer-length construction
rubric: readability
severity: nit
---

**Rule.** When passing or converting a ByteString, WideString, ByteStringView,
or WideStringView to a span, call its built-in .span() or .unsigned_span()
helper methods. Avoid manually constructing a pdfium::span from pointer and
length pairs like {str.c_str(), str.GetLength()} or {str.raw_str(),
str.GetLength()}.

**Why.** PDFium's string and string view classes provide dedicated span
accessors (.span() for character spans and .unsigned_span() for byte/unsigned
spans). Using these built-in helpers is more concise and idiomatic, and
eliminates the risk of pointer and length mismatches.

## Examples

Bad:

```cpp
// Manual span construction from raw pointer and length pairs
return WriteBlock({str.raw_str(), str.GetLength()});

// Manual span constructor invocation
pdfium::span<const char> char_span = pdfium::span(str.c_str(), str.GetLength());
```

Good:

```cpp
// Use unsigned_span() for byte/uint8_t spans
return WriteBlock(str.unsigned_span());

// Use span() for char or wchar_t spans
pdfium::span<const char> char_span = str.span();
```
