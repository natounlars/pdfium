---
name: pdfium/prefer-static-assert-over-enable-if-for-disallowed-types
description: When disallowing specific types in templates without alternate overloads, prefer static_assert with a diagnostic message inside the body over std::enable_if
rubric: readability
severity: should_fix
---

**Rule.** When disallowing specific types or template arguments where no
alternative overload is intended to match, use static_assert with an informative
error message inside the function body rather than SFINAE (std::enable_if /
std::enable_if_t). Reserve std::enable_if and overload constraints for selecting
among multiple valid template overloads.

**Why.** Excluding an invalid type via SFINAE when no other overload exists
produces unhelpful compiler errors stating that no matching function or
candidate template was found. A static_assert inside the function body generates
a clear, actionable diagnostic explaining exactly why the type is unsupported.

## Examples

Bad:

```cpp
template <typename T, typename... Args>
typename std::enable_if<!CanInternStrings<T>::value &&
                            !std::is_same<T, CPDF_Stream>::value,
                        RetainPtr<T>>::type
AppendNew(Args&&... args) {
  // ...
}
```

Good:

```cpp
template <typename T, typename... Args>
typename std::enable_if<!CanInternStrings<T>::value, RetainPtr<T>>::type
AppendNew(Args&&... args) {
  static_assert(!std::is_same<T, CPDF_Stream>::value,
                "Cannot append a CPDF_Stream directly");
  // ...
}
```
