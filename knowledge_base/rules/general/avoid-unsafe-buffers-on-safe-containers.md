---
name: pdfium/avoid-unsafe-buffers-on-safe-containers
description: When indexing safe containers or constructing WideStringView/ByteStringView from C-style strings, do not wrap expressions in UNSAFE_BUFFERS or UNSAFE_TODO
rubric: safety
severity: should_fix
---

**Rule.** Do not wrap safe container operations—such as indexing or element
access on WideString, ByteString, WideStringView, ByteStringView, pdfium::span,
or std::vector, or constructing 1-parameter WideStringView or ByteStringView
from a NUL-terminated C-style string pointer—in UNSAFE_BUFFERS() or
UNSAFE_TODO(). Reserve UNSAFE_BUFFERS() strictly for raw pointer arithmetic,
C-style arrays, or unchecked buffer operations.

**Why.** PDFium's string, string view, and span classes encapsulate their
internal buffers and provide checked element access or perform internal length
calculations safely. Wrapping safe container accesses or single-parameter string
view construction in UNSAFE_BUFFERS() or UNSAFE_TODO() adds redundant
boilerplate and unnecessary // SAFETY: comments, obscuring where genuinely
unsafe pointer operations take place.

## Examples

Bad:

```cpp
// Bad: Wrapping safe container indexing or string view construction in UNSAFE_BUFFERS/UNSAFE_TODO.
if (!FXSYS_IsDecimalDigit(UNSAFE_BUFFERS(csEntity[i]))) {
  return false;
}
auto view = UNSAFE_TODO(WideStringView(pFormat));
```

Good:

```cpp
// Good: Indexing and 1-parameter string view construction are safe without wrappers.
if (!FXSYS_IsDecimalDigit(csEntity[i])) {
  return false;
}
WideStringView view(pFormat);
```
