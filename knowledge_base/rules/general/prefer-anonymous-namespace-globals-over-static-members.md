---
name: pdfium/prefer-anonymous-namespace-globals-over-static-members
description: When implementing file-scoped mutable state, place variables in an anonymous namespace in the .cpp file with a g_ prefix instead of declaring static class members in headers
rubric: readability
severity: nit
---

**Rule.** Prefer defining file-scoped mutable global state in an anonymous
namespace in the .cpp source file using the g_ naming prefix (e.g.,
g_feature_enabled) rather than declaring static member variables on a class in
the header. Expose access via static class methods or nonmember functions when
needed, keeping the backing variable encapsulated in the implementation file.

**Why.** Declaring static data members in class headers exposes internal
implementation details and pollutes the header with private state. Moving the
state to an anonymous namespace in the source file encapsulates it, while using
the g_ prefix makes global mutable variables conspicuous and easy to audit
across the codebase.

## Examples

Bad:

```cpp
// In brotli_decoder.h:
class BrotliDecoder {
 public:
  static void SetBrotliEnabled(bool enabled);
  static bool GetBrotliEnabled();
 private:
  static bool enabled_;
};

// In brotli_decoder.cpp:
bool BrotliDecoder::enabled_ = false;
```

Good:

```cpp
// In brotli_decoder.h:
class BrotliDecoder {
 public:
  static void SetBrotliEnabled(bool enabled);
  static bool GetBrotliEnabled();
};

// In brotli_decoder.cpp:
namespace {
bool g_brotli_enabled = false;
}  // namespace

void BrotliDecoder::SetBrotliEnabled(bool enabled) {
  g_brotli_enabled = enabled;
}

bool BrotliDecoder::GetBrotliEnabled() {
  return g_brotli_enabled;
}
```
