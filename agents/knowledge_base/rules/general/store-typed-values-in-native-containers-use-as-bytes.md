---
name: pdfium/store-typed-values-in-native-containers-use-as-bytes
description: When storing uniform typed values to expose as byte spans, use native-type arrays and pdfium::as_bytes() instead of raw uint8_t byte buffers
rubric: readability
severity: should_fix
---

**Rule.** Store sequences of uniform typed values (such as uint32_t or numeric
IDs) in arrays or containers of their native type rather than in raw uint8_t
byte buffers. When raw byte representations are required, obtain a typed
pdfium::span and convert it with pdfium::as_bytes() instead of manually copying
bytes with fxcrt::spancpy(), pdfium::byte_span_from_ref(), or memcpy().

**Why.** Using native element types preserves type safety for container indexing
and element counts without manual byte-width arithmetic. It avoids redundant
byte-level serialization and copying during data construction while safely
exposing byte spans on demand via pdfium::as_bytes().

## Examples

Bad:

```cpp
struct KeyGen {
  void Generate(std::initializer_list<const int32_t> args) {
    auto remaining = pdfium::make_span(key_);
    for (const auto& arg : args) {
      remaining = fxcrt::spancpy(remaining, pdfium::byte_span_from_ref(arg));
    }
    key_len_ = args.size() * sizeof(uint32_t);
  }
  pdfium::span<const uint8_t> span() const {
    return pdfium::make_span(key_).first(key_len_);
  }
  size_t key_len_;
  uint8_t key_[128];
};
```

Good:

```cpp
class KeyGen {
 public:
  pdfium::span<const uint8_t> span() const {
    return pdfium::as_bytes(pdfium::make_span(key_).first(key_len_));
  }
 private:
  void Initialize(std::initializer_list<const int32_t> args) {
    auto key_span = pdfium::make_span(key_);
    for (const auto& arg : args) {
      key_span.front() = arg;
      key_span = key_span.subspan(1);
    }
    key_len_ = args.size();
  }
  size_t key_len_;
  uint32_t key_[32];
};
```
