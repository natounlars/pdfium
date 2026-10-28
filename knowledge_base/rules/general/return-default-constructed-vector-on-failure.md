---
name: pdfium/return-default-constructed-vector-on-failure
description: When returning an empty std::vector or DataVector on failure, return a default-constructed vector or {} instead of clearing a pre-allocated vector
rubric: safety
severity: nit
---

**Rule.** When a function encounters an error or failure path after
pre-allocating a std::vector, DataVector, or similar container, do not call
.clear() on the local variable and return it. Return a default-constructed empty
vector (such as return {}; or return DataVector<T>();) instead so that the
allocated memory is freed immediately rather than transferred to the caller.

**Why.** Calling .clear() resets the container's element count to zero but
retains its allocated capacity. Returning the cleared local vector moves the
allocated heap buffer to the caller, whereas returning a default-constructed
vector immediately destructs the local vector and releases its memory upon
returning.

## Examples

Bad:

```cpp
DataVector<uint8_t> result(stream->GetRawSize());
if (!stream->ReadRawData(0, result.data(), result.size())) {
  result.clear();
  return result;
}
return result;
```

Good:

```cpp
DataVector<uint8_t> result(stream->GetRawSize());
if (!stream->ReadRawData(0, result.data(), result.size())) {
  return {};  // Releases `result`'s allocated buffer immediately.
}
return result;
```
