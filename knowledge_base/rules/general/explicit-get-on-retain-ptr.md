---
name: pdfium/explicit-get-on-retain-ptr
description: When passing a RetainPtr to a function or method expecting a raw pointer, explicitly call .Get() rather than relying on implicit conversion.
rubric: readability
severity: nit
---

**Rule.** Explicitly call .Get() when passing a RetainPtr to a function or
method that expects a raw pointer. Avoid relying on RetainPtr's implicit
conversion operator (operator T*()) for parameter passing or pointer extraction.

**Why.** Calling .Get() makes the extraction of the raw pointer explicit at the
call site, improving code readability and clarifying ownership semantics without
depending on implicit type conversions.

## Examples

Bad:

```cpp
// RetainPtr<CPDF_Stream> pStream;
ByteString name = RealizeResource(pStream, "XObject");
```

Good:

```cpp
// RetainPtr<CPDF_Stream> pStream;
ByteString name = RealizeResource(pStream.Get(), "XObject");
```
