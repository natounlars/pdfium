---
name: pdfium/assert-invariants-in-trailing-else
description: When handling an exhaustive set of expected values with if/else chains, handle the final case in an else block and assert its invariant with CHECK_EQ
rubric: readability
severity: should_fix
---

**Rule.** When handling an exhaustive set of expected values via `if` / `else
if` chains, handle the final expected case in a trailing `else` block and assert
the invariant using `CHECK_EQ` (or `DCHECK_EQ`) rather than using another `else
if`.

**Why.** Using a trailing `else` block with an explicit assertion documents and
enforces exhaustiveness, preventing unexpected values from silently bypassing
handling and falling through.

## Examples

Bad:

```cpp
if (bpp_ == 8) {
  Handle8Bpp();
} else if (bpp_ == 4) {
  Handle4Bpp();
} else if (bpp_ == 1) {
  Handle1Bpp();
}
```

Good:

```cpp
if (bpp_ == 8) {
  Handle8Bpp();
} else if (bpp_ == 4) {
  Handle4Bpp();
} else {
  CHECK_EQ(bpp_, 1u);
  Handle1Bpp();
}
```
