---
name: pdfium/guard-identity-constants-with-static-assert
description: When a compile-time constant evaluates to an identity value where arithmetic is a no-op, assert it with static_assert and document omitted operations
rubric: readability
severity: should_fix
---

**Rule.** When a compile-time constant, scaling factor, or parameter evaluates
to an identity value (such as 1 for multiplication or division, or 0 for
addition) making arithmetic operations no-ops, enforce the identity with
`static_assert()` and omit the redundant operations in expressions. Add a
concise comment at the call site explaining that the operation was omitted
because the constant equals the identity value.

**Why.** Leaving no-op arithmetic operations (such as multiplying or dividing by
1) clutters calculations, but silently dropping terms obscures the underlying
mathematical formula and risks silent bugs if constants change. A
`static_assert()` guarantees compile-time enforcement of the assumption, while
comments maintain algorithmic readability.

## Examples

Bad:

```cpp
constexpr int kNumQuantizedLevels = 256;
constexpr int kQuantizationDegree = 255 / (kNumQuantizedLevels - 1);
...
temp_src[src_index++] =
    static_cast<uint8_t>(color / order * kQuantizationDegree);
...
index = index * kNumQuantizedLevels +
        src_span[src_span_idx + c] / kQuantizationDegree;
```

Good:

```cpp
constexpr int kNumQuantizedLevels = 256;
constexpr int kQuantizationDegree = 255 / (kNumQuantizedLevels - 1);
static_assert(kQuantizationDegree == 1);
...
// Multiplication by `kQuantizationDegree` is omitted as it is equal to 1.
temp_src[src_index++] = static_cast<uint8_t>(color / order);
...
// Division by `kQuantizationDegree` is omitted as it is equal to 1.
index = index * kNumQuantizedLevels + src_span[src_span_idx + c];
```
