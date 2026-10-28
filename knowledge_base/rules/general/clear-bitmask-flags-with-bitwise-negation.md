---
name: pdfium/clear-bitmask-flags-with-bitwise-negation
description: When stripping or handling individual flags from a bitmask, clear specific bits with bitwise NOT (`flags &= ~FLAG`) instead of resetting the variable to zero
rubric: correctness
severity: should_fix
---

**Rule.** When stripping, sanitizing, or consuming individual flags from a
bitmask variable or parameter, clear only the target bits using bitwise NOT
(e.g., flags &= ~FLAG or flags &= ~(FLAG_A | FLAG_B)) instead of resetting the
variable to 0. Ensure all remaining orthogonal flags combined in the mask are
preserved.

**Why.** Bitmask parameters frequently combine multiple orthogonal options via
bitwise OR. Zeroing or resetting the flags variable when processing a specific
flag unintentionally wipes all other flags passed by the caller, leading to lost
configuration or logic bugs.

## Examples

Bad:

```cpp
if (remove_security_deprecated) {
  flags = 0;
} else {
  flags &= ~FPDF_REMOVE_SECURITY;
}
file_maker.RemoveSecurity();
```

Good:

```cpp
if (flags == FPDF_REMOVE_SECURITY_DEPRECATED ||
    (flags & FPDF_REMOVE_SECURITY)) {
  flags &= ~FPDF_REMOVE_SECURITY;
  file_maker.RemoveSecurity();
}
if ((flags & FPDF_INCREMENTAL) && (flags & FPDF_NO_INCREMENTAL)) {
  flags &= ~(FPDF_INCREMENTAL | FPDF_NO_INCREMENTAL);
}
```
