---
name: pdfium/pass-non-pod-parameters-by-const-reference
description: When declaring parameters for non-POD or movable types, pass read-only inputs by const reference and movable sink values by value with std::move()
rubric: safety
severity: should_fix
---

**Rule.** Pass non-POD, struct, and container parameters by const reference
(const T&) when the function only reads them. Conversely, when a function or
constructor takes ownership of an argument to store it directly into a member
variable or container (a sink parameter), accept movable types (such as
ByteString, WideString, std::vector, std::set, or smart pointers) by value and
transfer ownership using std::move() rather than taking const T& and copying.

**Why.** Passing read-only complex types by value invokes unnecessary copy
constructors and heap allocations. Conversely, taking sink parameters by const
T& forces a deep copy even when callers provide temporary rvalues or pass
std::move(). Accepting sink parameters by value and moving them into destination
members allows zero-copy transfers for rvalues and a single copy plus move for
lvalues.

## Examples

Bad:

```cpp
// Bad: Passing read-only parameter by value
LoadState StartLoadDIB(CFX_Size max_size, ByteString decoder);

// Bad: Passing movable sink parameter by const reference and copying
void CPDF_FontSubsetter::SetObjectNumbers(const std::set<uint32_t>& obj_nums) {
  obj_nums_ = obj_nums;
}
```

Good:

```cpp
// Good: Passing read-only parameter by const reference
LoadState StartLoadDIB(const CFX_Size& max_size, const ByteString& decoder);

// Good: Passing movable sink parameter by value and moving into member
void CPDF_FontSubsetter::SetObjectNumbers(std::set<uint32_t> obj_nums) {
  obj_nums_ = std::move(obj_nums);
}
```
