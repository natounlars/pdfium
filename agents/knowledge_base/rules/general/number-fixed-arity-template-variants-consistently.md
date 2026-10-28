---
name: pdfium/number-fixed-arity-template-variants-consistently
description: When defining fixed-arity template or helper class variants, include explicit arity numbers consistently on all variants rather than leaving the base variant unnumbered
rubric: readability
severity: should_fix
---

**Rule.** When providing fixed-arity variants of a template class, struct, or
helper (such as `ZipView2`, `ZipView3`), number all variants consistently with
their arity (e.g., `ZipView2` and `ZipView3`) rather than leaving the base or
initial variant unnumbered (e.g., `ZipView` and `ZipView3`).

**Why.** Explicitly numbering all variants in an arity-specific family makes
their relationship obvious, avoids confusion over whether an unnumbered type is
a variadic template or a binary/unary implementation, and ensures a consistent
naming scheme when new arities are added.

## Examples

Bad:

```cpp
// Bad: initial 2-element variant is unnumbered while 3-element variant is numbered.
template <typename T, typename U>
class ZipView {
  // ...
};

template <typename T, typename U, typename V>
class ZipView3 {
  // ...
};
```

Good:

```cpp
// Good: both fixed-arity variants are explicitly and consistently numbered.
template <typename T, typename U>
class ZipView2 {
  // ...
};

template <typename T, typename U, typename V>
class ZipView3 {
  // ...
};
```
