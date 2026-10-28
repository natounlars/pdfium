---
name: pdfium/use-range-constructor-instead-of-sizing-and-memcpy
description: When populating a DataVector, FixedSizeDataVector, or std::vector from a span or buffer, use range or iterator constructors instead of sizing and copying
rubric: readability
severity: nit
---

**Rule.** When initializing or returning a container such as DataVector,
FixedSizeDataVector, or std::vector from an existing span, raw buffer, or
pointer-and-size pair, construct the vector directly using its iterator or
pointer range constructor (e.g. DataVector<T>(span.begin(), span.end()) or
DataVector<T>(ptr, ptr + size)). Do not allocate a sized vector with
DataVector<T>(size) or .resize(size) and subsequently copy elements via memcpy,
spancpy, fxcrt::spancpy, or std::copy.

**Why.** Direct range construction expresses intent concisely and avoids the
overhead of value-initializing / zero-filling vector elements before overwriting
them. Additionally, range constructors avoid redundant manual memory copies and
safely handle empty ranges without undefined behavior from null pointers in
memcpy.

## Examples

Bad:

```cpp
// Bad: Pre-sizing vector and manually copying from span or pointer.
DataVector<uint8_t> result(span.size());
fxcrt::spancpy(pdfium::span(result), span);
return result;

DataVector<uint8_t> from_raw(size);
memcpy(from_raw.data(), data.get(), size);
return from_raw;
```

Good:

```cpp
// Good: Direct construction using iterator range or pointer range.
return DataVector<uint8_t>(span.begin(), span.end());

return DataVector<uint8_t>(data.get(), data.get() + size);
```
