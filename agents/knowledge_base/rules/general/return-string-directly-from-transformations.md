---
name: pdfium/return-string-directly-from-transformations
description: When transforming or encoding strings, return ByteString or WideString directly instead of converting to intermediate std::vector containers that force unnecessary memory copies
rubric: safety
severity: should_fix
---

**Rule.** When writing string transformation, encoding, or parsing helpers that
process string inputs, return matching string types (such as `ByteString` or
`WideString`) directly rather than intermediate `std::vector<uint8_t>` or
`std::vector<char>` containers. Retaining the string type avoids heap
allocations and memory copies, especially on fallback or no-op paths.

**Why.** Converting a `ByteString` or `WideString` to an intermediate
`std::vector` forces deep memory allocations and buffer copying. Returning the
string type directly enables zero-copy or move semantics on early exits and
direct initialization from output streams.

## Examples

Bad:

```cpp
std::vector<uint8_t, FxAllocAllocator<uint8_t>> FDFToURLEncodedData(
    const ByteString& input) {
  std::unique_ptr<CFDF_Document> pFDF =
      CFDF_Document::ParseMemory(input.unsigned_span());
  if (!pFDF)
    return {input.begin(), input.end()};
  // ... encode into std::vector ...
}
```

Good:

```cpp
ByteString FDFToURLEncodedData(ByteString buffer) {
  std::unique_ptr<CFDF_Document> pFDF =
      CFDF_Document::ParseMemory(buffer.unsigned_span());
  if (!pFDF)
    return buffer;
  // ... encode into ByteString ...
}
```
