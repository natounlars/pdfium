---
name: pdfium/verify-early-return-null-checks
description: When writing early-return null checks before dereferencing a pointer, verify the condition checks for null (!ptr or == nullptr) rather than truthiness (ptr)
rubric: correctness
severity: blocking
---

**Rule.** When guarding pointer dereferences with early returns or error
bailouts, verify that the condition checks for a null or invalid pointer (`!ptr`
or `ptr == nullptr`) before falling through to access its members. Do not invert
the condition by returning when the pointer is valid (`if (ptr)`), which causes
execution to fall through and dereference null pointers.

**Why.** Inverting an early-return null check causes the function to bail out
prematurely on valid pointers and continue executing on null pointers, resulting
in immediate null pointer dereference crashes or undefined behavior at runtime.

## Examples

Bad:

```cpp
CPWL_Wnd* pWnd = GetPWLWindow(pPageView);
if (pWnd)
  return nullptr;

return static_cast<CFFL_PerWindowData*>(pWnd->GetAttachedData());
```

Good:

```cpp
CPWL_Wnd* pWnd = GetPWLWindow(pPageView);
if (!pWnd)
  return nullptr;

return static_cast<CFFL_PerWindowData*>(pWnd->GetAttachedData());
```
