---
name: pdfium/prefer-std-array-for-fixed-size-members
description: Prefer std::array<T, N> over raw C-style arrays for fixed-size members, local buffers, and lookup tables to avoid pointer decay, redundant spans, and UNSAFE_BUFFERS
rubric: safety
severity: should_fix
---

**Rule.** Prefer `std::array<T, N>` over raw C-style arrays (`T arr[N]` or
`kTable[]`) for fixed-size member variables, local stack buffers, collections,
and compile-time lookup tables. Do not declare raw arrays and wrap them in
separate `pdfium::span` or `base::span` variables. Use `std::array` directly so
member fields support standard value semantics (copy/move construction and
assignment) and member initializer lists, while local buffers and tables prevent
array-to-pointer decay, avoid `UNSAFE_BUFFERS()` annotations under
`-Wunsafe-buffer-usage`, and provide standard container member access
(`.size()`, `.data()`, iterators) with direct `pdfium::span` interoperability
(including `fxcrt::Copy` and `fxcrt::spancpy`).

**Why.** Raw C-style arrays decay to raw pointers upon access, lose bounds
information, cannot be directly copy-constructed or assigned in class
initializers, and require `UNSAFE_BUFFERS()` annotations or verbose
`pdfium::make_span()` wrapping when indexed or passed to span-based helpers.
Wrapping a raw array in a separate span adds redundant intermediate views and
leaves the underlying unmanaged array exposed. In contrast, `std::array`
provides standard container value semantics, explicit compile-time sizing, safe
indexing without unsafe buffer opt-outs, and direct implicit conversion to
`pdfium::span`.

## Examples

Bad:

```cpp
// Member fields using raw array with manual copy:
class TextData {
  float matrix_[4] = {1.0f, 0.0f, 0.0f, 1.0f};
  TextData(const TextData& that) {
    fxcrt::spancpy(pdfium::make_span(matrix_), pdfium::make_span(that.matrix_));
  }
};

// Local stack buffer declared as raw array and wrapped in a span:
uint32_t words[64];
pdfium::span<uint32_t, 64> words_span(words);
for (size_t i = 0; i < 16; ++i) {
  words_span[i] = ComputeWord(i);
}

// Struct member or lookup table requiring UNSAFE_BUFFERS:
struct Context {
  uint32_t table[kSize];
};
UNSAFE_BUFFERS(pContext->table[i] = val);

static constexpr uint8_t kPrefix[] = {0xc0, 0xe0, 0xf0};
buffer += UNSAFE_BUFFERS(kPrefix[byte_size - 2]) | (code_point / order);
```

Good:

```cpp
// Member fields using std::array with direct value semantics:
class TextData {
  std::array<float, 4> matrix_ = {1.0f, 0.0f, 0.0f, 1.0f};
  TextData(const TextData& that) : matrix_(that.matrix_) {}
};

// Local stack buffer using std::array directly:
std::array<uint32_t, 64> words;
for (size_t i = 0; i < 16; ++i) {
  words[i] = ComputeWord(i);
}

// Struct member and lookup table using std::array:
struct Context {
  std::array<uint32_t, kSize> table;
};
pContext->table[i] = val;

static constexpr std::array<uint8_t, 3> kPrefix = {{0xc0, 0xe0, 0xf0}};
buffer += kPrefix[byte_size - 2] | (code_point / order);
```
