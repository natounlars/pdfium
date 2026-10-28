---
name: pdfium/prefer-span-over-raw-span-for-locals
description: Use pdfium::span for locals and parameters while reserving pdfium::raw_span for members, documenting any deliberate bare span members
rubric: safety
severity: should_fix
---

**Rule.** Do not use `pdfium::raw_span` for local stack variables or function
parameters; use `pdfium::span` instead. Reserve `pdfium::raw_span` for class and
struct member fields where MiraclePtr (BackupRefPtr) protection is required. If
deliberately declaring a bare `pdfium::span` member variable instead of
`pdfium::raw_span` (such as to avoid ref-count churn in lightweight value
objects or self-slicing views), add an explanatory comment documenting why
`raw_span` was bypassed.

**Why.** `pdfium::raw_span` wraps `raw_ptr` to provide MiraclePtr (BackupRefPtr)
protection against use-after-free bugs on heap-allocated class members. Using
`raw_span` for local stack variables or parameters incurs unnecessary
reference-tracking and pointer-arithmetic overhead with no safety benefit for
stack-bounded lifetimes. Conversely, member fields holding memory views should
default to `pdfium::raw_span`; documenting deliberate exclusions clarifies
performance-critical trade-offs and prevents maintainers from mistakenly
re-adding MiraclePtr wrappers or questioning the omission.

## Examples

Bad:

```cpp
// BAD: Using raw_span for local stack variables or function parameters incurs BackupRefPtr overhead.
void Decode(pdfium::raw_span<const uint8_t> input) {
  pdfium::raw_span<const uint8_t> line_prev = input;
  uint32_t val = line_prev.take_first_elem() << 6;
}

// BAD: Bare span member variable without documenting why raw_span was bypassed.
class StringView {
 protected:
  pdfium::span<const char> m_Span;
};
```

Good:

```cpp
// GOOD: Use pdfium::span for function parameters and local stack views.
void Decode(pdfium::span<const uint8_t> input) {
  pdfium::span<const uint8_t> line_prev = input;
  uint32_t val = line_prev.take_first_elem() << 6;
}

// GOOD: Bare span member includes an explanatory comment documenting the raw_span exemption.
class StringView {
 protected:
  // Not a raw_span<> because StringView is passed by value without ref-count churn.
  pdfium::span<const char> m_Span;
};
```
