---
name: pdfium/remove-obsolete-nodiscard-on-container-returns
description: When refactoring methods from out-parameter buffers to returning self-describing containers, remove obsolete [[nodiscard]] attributes that guarded legacy buffer-size returns
rubric: readability
severity: nit
---

**Rule.** When refactoring a method from writing into an output buffer and
returning a byte count to returning a self-describing container (such as
DataVector, FixedSizeDataVector, std::vector, or ByteString) directly, remove
[[nodiscard]] if its original purpose was only to ensure callers did not ignore
the valid length of the out-parameter buffer.

**Why.** [[nodiscard]] is necessary on functions returning a byte count into a
caller-supplied buffer to prevent callers from reading uninitialized or invalid
trailing bytes. When returning self-describing containers directly by value, the
container encapsulates its own size and lifetime, making legacy [[nodiscard]]
attributes redundant noise.

## Examples

Bad:

```cpp
// Legacy [[nodiscard]] left over from when the function wrote into an out-param buffer and returned size_t.
[[nodiscard]] DataVector<uint8_t> EncryptContent(
    uint32_t objnum,
    uint32_t gennum,
    pdfium::span<const uint8_t> source) const;
```

Good:

```cpp
DataVector<uint8_t> EncryptContent(
    uint32_t objnum,
    uint32_t gennum,
    pdfium::span<const uint8_t> source) const;
```
