---
name: pdfium/avoid-passing-redundant-member-derived-arguments
description: In non-static member functions, operate directly on `this` and member variables instead of passing redundant self-parameters, member-derived values, or member out-pointers
rubric: design
severity: should_fix
---

**Rule.** Do not pass or accept redundant instance parameters, member variables,
member-derived expressions, or member out-parameter pointers in non-static
member functions when the state is accessible directly via `this`:

1. Do not pass an instance (pointer, reference, or smart pointer like `RetainPtr<T>`) of the enclosing class to a non-static member function—operate directly on `this`. If a function must operate generically across arbitrary instances, declare it as a `static` member function or a free function instead.
2. In private or internal member helpers, do not pass member variables (`m_...` or `..._`), member-derived calculations (such as offsets, positions, or sizes), or member out-parameters (e.g., status, result, or error pointers). Read, compute, and mutate member fields directly inside the helper.

**Why.** Non-static member functions already execute in the context of the
instance and share direct access to its state via `this`. Passing explicit
`self` pointers/references, redundant member variables, or member addresses
introduces parameter clutter, call-site boilerplate, indirection, and confusion
over whether caller state diverges from instance state or whether `*this` vs. an
unrelated instance is being operated on.

## Examples

Bad:

```cpp
// Bad: Member function accepts a redundant parameter of its own class type.
FontStyleInfo CFX_Face::GetFontStyleInfo(
    const RetainPtr<CFX_Face>& face) const {
  if (face->IsBold()) {
    return FontStyleInfo::kBold;
  }
  return FontStyleInfo::kNormal;
}

// Bad: Passing member-derived offset or member address as out-parameter.
uint32_t start_position = cur_position_ - 1;
if (start_char == '/') {
  return HandleName(start_position);
}

if (!ReadNextChunk(&status_)) {
  status_ = Status::kError;
}
```

Good:

```cpp
// Good: Member function operates directly on *this without a self-parameter.
FontStyleInfo CFX_Face::GetFontStyleInfo() const {
  if (IsBold()) {
    return FontStyleInfo::kBold;
  }
  return FontStyleInfo::kNormal;
}

// Good: Helpers derive state and mutate member variables directly.
if (start_char == '/') {
  return HandleName();  // Computes start_position from cur_position_ internally.
}

if (!ReadNextChunk()) {  // Reads buffer_ and mutates status_ directly.
  status_ = Status::kError;
}
```
