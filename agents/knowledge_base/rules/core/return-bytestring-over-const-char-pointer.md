---
name: pdfium/core/return-bytestring-over-const-char-pointer
description: When defining internal class methods that return string data, return ByteString or WideString instead of raw C-style string pointers like const char*
rubric: readability
severity: should_fix
---

**Rule.** Prefer returning PDFium string value types (`ByteString` or
`WideString`) rather than raw C-style character pointers (`const char*` or
`const wchar_t*`) in internal C++ class interfaces. Use string view types
(`ByteStringView` or `WideStringView`) for non-owning read-only parameters or
view accessors where appropriate, but avoid returning raw character pointers.

**Why.** Raw character pointers lack length information and force callers to
perform repeated string wrapping or strlen operations. Returning `ByteString` or
`WideString` provides safe memory management, retains string length, and
simplifies caller code.

## Examples

Bad:

```cpp
class CFX_Face {
 public:
  const char* GetFamilyName() const;
  const char* GetStyleName() const;
};
```

Good:

```cpp
class CFX_Face {
 public:
  ByteString GetFamilyName() const;
  ByteString GetStyleName() const;
};
```
