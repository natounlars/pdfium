---
name: pdfium/avoid-redundant-this-prefix
description: When accessing class member variables or calling member functions in non-dependent contexts, access members directly instead of using redundant this-> prefixes
rubric: readability
severity: nit
---

**Rule.** Do not use redundant `this->` prefixes when accessing class member
variables or invoking member functions in non-dependent contexts. Refer to
member variables (such as `m_foo` or `foo_`) and member methods directly unless
explicit `this->` qualification is strictly necessary for template dependent
name lookup.

**Why.** In C++ member functions, class members are already within scope and
distinguished from local variables by naming conventions. Adding `this->`
creates unnecessary visual noise and non-idiomatic clutter outside of template
dependent name resolution.

## Examples

Bad:

```cpp
RetainPtr<const CPDF_StreamAcc> GetStreamAcc() const {
  return this->m_pStreamAcc;
}

void SetTransform(const CFX_Matrix& matrix) {
  this->m_Matrix = matrix;
  this->UpdateBounds();
}
```

Good:

```cpp
RetainPtr<const CPDF_StreamAcc> GetStreamAcc() const {
  return m_pStreamAcc;
}

void SetTransform(const CFX_Matrix& matrix) {
  m_Matrix = matrix;
  UpdateBounds();
}
```
