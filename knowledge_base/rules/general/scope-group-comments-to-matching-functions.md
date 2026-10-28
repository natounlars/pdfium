---
name: pdfium/scope-group-comments-to-matching-functions
description: When refactoring a function out of a helper or wrapper group, relocate the shared comment and add a dedicated doc comment for the distinct function
rubric: readability
severity: should_fix
---

**Rule.** When a function is refactored away from being a simple wrapper or
group member, update or relocate any preceding group comment so it does not
inaccurately describe the function, and provide a dedicated doc comment
explaining the function's specific behavior.

**Why.** Group comments describing a batch of simple wrapper or helper functions
become misleading when one function is modified to implement distinct,
non-trivial logic. Relocating group comments and giving distinct methods their
own descriptive comments keeps interface documentation accurate.

## Examples

Bad:

```cpp
// Commonly used wrappers for UseTTCharmap().
static bool UseTTCharmapUnicode(const RetainPtr<CFX_Face>& face);
static bool UseTTCharmapMSSymbol(const RetainPtr<CFX_Face>& face) {
  return UseTTCharmap(face, 3, 0);
}
```

Good:

```cpp
// Tries to select any Unicode character map.
static bool UseTTCharmapUnicode(const RetainPtr<CFX_Face>& face);

// Commonly used wrappers for UseTTCharmap().
static bool UseTTCharmapMSSymbol(const RetainPtr<CFX_Face>& face) {
  return UseTTCharmap(face, 3, 0);
}
```
