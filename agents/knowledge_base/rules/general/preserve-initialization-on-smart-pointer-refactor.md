---
name: pdfium/preserve-initialization-on-smart-pointer-refactor
description: When refactoring raw pointers to smart pointers such as RetainPtr<T>, preserve initializations from arguments or source objects rather than default-constructing null pointers.
rubric: correctness
severity: blocking
---

**Rule.** When refactoring raw pointer variables to smart pointers (such as
`RetainPtr<T>` or `std::unique_ptr<T>`), ensure that initializations from
parameters, callers, or existing source objects are preserved in the declaration
or constructor call. Avoid default-constructing an uninitialized or null smart
pointer immediately before pointer-guarded loops (`while (ptr)`) or conditions
(`if (ptr)`).

**Why.** Default-constructing smart pointers like `RetainPtr<T>` initializes
them to `nullptr`. Omitting the source pointer or argument initialization leaves
the variable null, causing subsequent `while (ptr)` loops or `if (ptr)`
conditionals to skip execution entirely.

## Examples

Bad:

```cpp
// Refactored from raw CPDF_Dictionary* pDict without preserving initialization:
RetainPtr<CPDF_Dictionary> dictionary_to_check;
while (dictionary_to_check) {
  // Loop never executes because smart pointer defaults to null.
  dictionary_to_check = dictionary_to_check->GetDictFor("Parent");
}
```

Good:

```cpp
// Preserve initialization from source object / parameter:
RetainPtr<CPDF_Dictionary> dictionary_to_check(pDict);
while (dictionary_to_check) {
  dictionary_to_check = dictionary_to_check->GetDictFor("Parent");
}
```
