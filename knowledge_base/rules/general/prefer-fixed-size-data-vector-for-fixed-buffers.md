---
name: pdfium/prefer-fixed-size-data-vector-for-fixed-buffers
description: When allocating or storing fixed-size heap buffers that do not require dynamic resizing, prefer FixedSizeDataVector over resizable DataVector or std::vector
rubric: readability
severity: should_fix
---

**Rule.** Prefer `FixedSizeDataVector` (constructed via
`FixedSizeDataVector<T>::Zeroed(size)` or
`FixedSizeDataVector<T>::Uninit(size)`) over resizable `DataVector`
(`std::vector`) for heap-allocated buffers that have a fixed size known at
allocation and do not need dynamic resizing or element insertions. Use
`TryZeroed()` or `TryUninit()` when allocation failure should be handled
gracefully.

**Why.** `FixedSizeDataVector` makes fixed capacity and
zero-versus-uninitialized allocation semantics explicit, prevents accidental
vector reallocations and copies, and enforces safe span-based data access.

## Examples

Bad:

```cpp
// Resizable DataVector used for fixed-capacity buffers:
DataVector<uint8_t> decode_stack_;
DataVector<uint32_t> codes_;

void Init(size_t stack_size, size_t code_count) {
  decode_stack_.resize(stack_size);
  codes_.resize(code_count);
}
```

Good:

```cpp
// FixedSizeDataVector explicitly conveys fixed capacity:
FixedSizeDataVector<uint8_t> decode_stack_;
FixedSizeDataVector<uint32_t> codes_;

void Init(size_t stack_size, size_t code_count) {
  decode_stack_ = FixedSizeDataVector<uint8_t>::Zeroed(stack_size);
  codes_ = FixedSizeDataVector<uint32_t>::Zeroed(code_count);
}
```
