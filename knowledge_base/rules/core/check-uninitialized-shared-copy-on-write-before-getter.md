---
name: pdfium/core/check-uninitialized-shared-copy-on-write-before-getter
description: When guarding SharedCopyOnWrite setters against redundant copies by comparing with current values, check whether the handle is uninitialized before calling getters
rubric: correctness
severity: blocking
---

**Rule.** When guarding a SharedCopyOnWrite setter against redundant
modifications by comparing against the current value, always check whether the
underlying handle is uninitialized (!ref_) before invoking the getter. State
getters dereference ref_.GetObject() without null checks, whereas GetModify()
lazily allocates the instance on mutation.

**Why.** SharedCopyOnWrite handles are lazily allocated and can hold a null
pointer when uninitialized. Calling a getter before verifying the handle's
existence results in a null pointer dereference before GetModify() can lazily
construct the underlying data object.

## Examples

Bad:

```cpp
void CPDF_TextState::SetFontSize(float size) {
  if (GetFontSize() != size) {
    ref_.GetModify()->m_FontSize = size;
  }
}
```

Good:

```cpp
void CPDF_TextState::SetFontSize(float size) {
  if (!ref_ || GetFontSize() != size) {
    ref_.GetModify()->m_FontSize = size;
  }
}
```
