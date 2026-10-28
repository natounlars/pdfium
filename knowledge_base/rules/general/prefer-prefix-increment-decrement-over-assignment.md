---
name: pdfium/prefer-prefix-increment-decrement-over-assignment
description: When adjusting an integer count or variable by one, prefer prefix operators (++var, --var) over arithmetic assignments (var += 1, var -= 1)
rubric: readability
severity: nit
---

**Rule.** When incrementing or decrementing an integer variable or counter by
one, prefer prefix increment or decrement operators (`++var`, `--var`) over
arithmetic assignment expressions (`var += 1`, `var -= 1`). Reserve compound
arithmetic assignment for adjustments by values other than one.

**Why.** Prefix increment and decrement operators are the idiomatic, concise C++
standard for single-step count adjustments, avoiding unnecessarily verbose
arithmetic assignment syntax.

## Examples

Bad:

```cpp
page_count_ -= 1;
retries += 1;
```

Good:

```cpp
--page_count_;
++retries;
```
