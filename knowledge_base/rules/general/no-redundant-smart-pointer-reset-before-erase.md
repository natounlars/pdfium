---
name: pdfium/no-redundant-smart-pointer-reset-before-erase
description: When erasing smart pointer elements (such as RetainPtr or std::unique_ptr) from a container, do not manually check or call Reset() beforehand
rubric: readability
severity: nit
---

**Rule.** Do not manually check or call `Reset()` (or `reset()`) on smart
pointer elements (such as `RetainPtr` or `std::unique_ptr`) prior to erasing
them from a container. Erasing elements from a container automatically invokes
their destructors and releases the smart pointer.

**Why.** Container element erasure destroys the element, which automatically
releases or decrements the refcount of smart pointers. Manually resetting
elements beforehand is redundant dead code.

## Examples

Bad:

```cpp
if (m_XFAPageList[page_index]) {
  m_XFAPageList[page_index].Reset();
}
m_XFAPageList.erase(m_XFAPageList.begin() + page_index);
```

Good:

```cpp
m_XFAPageList.erase(m_XFAPageList.begin() + page_index);
```
