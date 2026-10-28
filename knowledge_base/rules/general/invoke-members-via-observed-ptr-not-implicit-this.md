---
name: pdfium/invoke-members-via-observed-ptr-not-implicit-this
description: When guarding lifetime across re-entrant calls with ObservedPtr on this, invoke member and base-class methods and fields via the observed pointer instead of implicit this
rubric: safety
severity: should_fix
---

**Rule.** When tracking or protecting an object's lifetime across re-entrant
callbacks, notifications, or event dispatches using `ObservedPtr<T>` (e.g.
`ObservedPtr<T> this_observed(this);` or `ObservedPtr<T> observer(this);`),
invoke member functions, base-class methods (e.g.
`this_observed->BaseClass::Method()`), and access member fields explicitly
through the observed pointer rather than implicitly or explicitly on raw `this`.
Always verify that the observed pointer remains valid/non-null after any
operation that could trigger re-entrant destruction before dereferencing it or
continuing execution.

**Why.** Re-entrant callbacks, JS execution, event dispatches, or observer
notifications can destroy the current instance. While `ObservedPtr`
automatically resets to `nullptr` when the underlying `Observable` is destroyed,
raw `this` becomes a dangling pointer. Invoking member methods, evaluating
member expressions in arguments, or calling base-class methods directly on
`this` bypasses lifetime tracking and causes use-after-free vulnerabilities.

## Examples

Bad:

```cpp
ObservedPtr<CPWL_ComboBox> this_observed(this);
// Member method called on implicit `this` as argument to notification.
this_observed->GetFillerNotify()->QueryWherePopup(
    GetAttachedData(), fPopupMin, fPopupMax, &bBottom, &fPopupRet);
if (!this_observed) {
  return;
}
// Base-class method called without this_observed-> prefix.
this_observed->old_window_rect_ = CPWL_Wnd::GetWindowRect();

ObservedPtr<CPDFSDK_Widget> observer(this);
if (!observer->IsAppearanceValid()) {
  // Method called on implicit `this`.
  ResetAppearance(std::nullopt, CPDFSDK_Widget::kValueUnchanged);
}
```

Good:

```cpp
ObservedPtr<CPWL_ComboBox> this_observed(this);
// Invoke member method explicitly via ObservedPtr.
this_observed->GetFillerNotify()->QueryWherePopup(
    this_observed->GetAttachedData(), fPopupMin, fPopupMax, &bBottom,
    &fPopupRet);
if (!this_observed) {
  return;
}
// Invoke base-class method explicitly via ObservedPtr.
this_observed->old_window_rect_ = this_observed->CPWL_Wnd::GetWindowRect();

ObservedPtr<CPDFSDK_Widget> observer(this);
if (!observer->IsAppearanceValid()) {
  // Invoke member method through observer.
  observer->ResetAppearance(std::nullopt, CPDFSDK_Widget::kValueUnchanged);
}
```
