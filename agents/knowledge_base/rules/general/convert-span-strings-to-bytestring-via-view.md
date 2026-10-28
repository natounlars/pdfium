---
name: pdfium/convert-span-strings-to-bytestring-via-view
description: When converting span-compatible string types like rust::Str to ByteString, construct ByteStringView directly instead of passing pointer and size in UNSAFE_BUFFERS
rubric: safety
severity: should_fix
---

**Rule.** When converting span-compatible string types or contiguous ranges
(such as `rust::Str`, `std::string_view`, or `pdfium::span<const char>`) to
`ByteString` or `WideString`, construct a `ByteStringView` or `WideStringView`
directly from the object (e.g. `ByteString(ByteStringView(str))`). Do not unpack
`.data()` and `.size()` pointers inside an `UNSAFE_BUFFERS` block.

**Why.** `ByteStringView` and `WideStringView` safely accept `pdfium::span` and
span-compatible contiguous string views without requiring unsafe pointer
extraction. Deconstructing a contiguous object into `.data()` and `.size()` to
invoke pointer-based constructors requires `UNSAFE_BUFFERS` and bypasses span
bounds safety.

## Examples

Bad:

```cpp
// Bad: Decomposing a span-compatible object into pointer and size requires UNSAFE_BUFFERS.
rust::Str skrifa_result = skrifa_font_->font->family_name();
ByteString name = UNSAFE_BUFFERS(
    ByteString(skrifa_result.data(), skrifa_result.size()));
```

Good:

```cpp
// Good: Construct ByteStringView directly from the span-compatible range.
rust::Str skrifa_result = skrifa_font_->font->family_name();
ByteString name = ByteString(ByteStringView(skrifa_result));
```
