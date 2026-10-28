---
name: pdfium/delegate-string-overloads-to-string-view
description: When defining overloaded string methods or operators, delegate raw pointer and owning string overloads to a common string view helper
rubric: design
severity: should_fix
---

**Rule.** When implementing overloaded methods or operators for multiple string
types (such as const char*, const wchar_t*, ByteString, or WideString), delegate
them to a common overload or helper accepting a string view (ByteStringView,
WideStringView, or std::string_view). Do not duplicate string length
calculations, reinterpret casts, or buffer-append logic in each individual
overload.

**Why.** Centralizing string conversions and buffer operations in a single
string view helper eliminates duplicated pointer arithmetic and length
calculations (strlen, wcslen), reducing maintenance burden and the risk of
buffer overflow or indexing bugs.

## Examples

Bad:

```cpp
WideTextBuffer& WideTextBuffer::operator<<(const wchar_t* lpsz) {
  AppendSpan(
      {reinterpret_cast<const uint8_t*>(lpsz), wcslen(lpsz) * sizeof(wchar_t)});
  return *this;
}

WideTextBuffer& WideTextBuffer::operator<<(const WideString& str) {
  AppendSpan({reinterpret_cast<const uint8_t*>(str.c_str()),
              str.GetLength() * sizeof(wchar_t)});
  return *this;
}
```

Good:

```cpp
void WideTextBuffer::AppendWideString(WideStringView str) {
  AppendSpan(pdfium::as_bytes(str.span()));
}

WideTextBuffer& WideTextBuffer::operator<<(WideStringView str) {
  AppendWideString(str);
  return *this;
}

WideTextBuffer& WideTextBuffer::operator<<(const wchar_t* lpsz) {
  AppendWideString(WideStringView(lpsz));
  return *this;
}

WideTextBuffer& WideTextBuffer::operator<<(const WideString& str) {
  AppendWideString(str.AsStringView());
  return *this;
}
```
