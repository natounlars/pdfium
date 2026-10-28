---
name: pdfium/order-declarations-for-destruction-lifetime
description: When declaring class members or local variables where one object references or views another, declare referenced objects before referencing members or views to ensure safe reverse-destruction order.
rubric: safety
severity: blocking
---

**Rule.** Declare referenced objects and owning backing containers (such as
DataVector, FixedSizeDataVector, std::vector, ByteString, WideString, or
std::unique_ptr<T>) before objects, members, or non-owning views (such as
pdfium::span, std::string_view, ByteStringView, raw_ptr<T>, raw_ref<T>, or raw
pointers) that reference or point to them within the same class, struct, test
fixture, or local scope. Because C++ destroys non-static data members and local
variables in reverse order of declaration (LIFO), declaring referenced objects
first ensures they outlive referencing entities during teardown. Additionally,
when declaring or hoisting an owning buffer in an outer scope specifically to
manage the backing lifetime of a view across conditional branches, add a comment
documenting that lifetime relationship.

**Why.** C++ destroys local variables and class data members in exact reverse
order of their declaration. If an object holding a non-owning pointer,
reference, or view is declared before the object it references, the referenced
object will be destroyed first, causing dangling pointers, dangling spans, or
use-after-free hazards during object destruction or test fixture teardown.
Documenting outer-scoped backing buffers clarifies why the buffer has broad
scope and prevents accidental refactorings from moving it into an inner block
where its view would dangle.

## Examples

Bad:

```cpp
// Bad: Referencing member declared before referenced member.
class FPDFSysFontInfoTest : public EmbedderTest {
  TrackingFontInfo tracking_font_info_ = {};
  int enum_fonts_call_count_ = 0;
};

// Bad: View declared before backing buffer, and missing outer scope comment.
pdfium::span<const uint8_t> pSrcLine;
DataVector<uint8_t> temp_buffer;
if (stream_truncated) {
  temp_buffer = ReadFallback();
  pSrcLine = temp_buffer;
}
```

Good:

```cpp
// Good: Referenced member declared first, outliving tracking member on destruction.
class FPDFSysFontInfoTest : public EmbedderTest {
  int enum_fonts_call_count_ = 0;
  TrackingFontInfo tracking_font_info_ = {};
};

// Good: Backing buffer declared before view and documented for outer lifetime scope.
// Backing buffer for `pSrcLine` when the stream is truncated.
DataVector<uint8_t> temp_buffer;
pdfium::span<const uint8_t> pSrcLine;
if (stream_truncated) {
  temp_buffer = ReadFallback();
  pSrcLine = temp_buffer;
}
```
