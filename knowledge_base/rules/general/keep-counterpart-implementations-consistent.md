---
name: pdfium/keep-counterpart-implementations-consistent
description: When implementing or updating counterpart logic across sibling files or layers, keep control flow, variable naming, and structure consistent across implementations
rubric: readability
severity: should_fix
---

**Rule.** When maintaining or adding counterpart implementations of the same
algorithm or logic across different files or layers (such as core and SDK
components), keep control flow, variable naming, and structure consistent. Avoid
introducing arbitrary stylistic divergence or convoluted conditional branches
when an established, simpler structure exists in counterpart code.

**Why.** Keeping counterpart implementations aligned in naming and structure
simplifies cross-file diffing, reduces cognitive load during reviews, and
ensures bug fixes or behavioral updates can be audited and ported consistently
across layers.

## Examples

Bad:

```cpp
// In core component (diverging from existing SDK counterpart)
bool use_continuous_formatting_for_word = use_continuous_formatting;
if (use_continuous_formatting_for_word && has_word && word.is_rtl()) {
  use_continuous_formatting_for_word = false;
}
if (use_continuous_formatting_for_word) {
  // ...
}
```

Good:

```cpp
// Matching structure and naming in SDK counterpart
const bool is_rtl = has_word && word.is_rtl();
if (use_continuous_formatting && !is_rtl) {
  // ...
}
```
