---
name: pdfium/no-side-effects-in-check
description: When verifying invariants with CHECK or CHECK_* macros, execute expressions with side effects or state mutations in separate statements beforehand
rubric: readability
severity: should_fix
---

**Rule.** Do not execute expressions with side effects, state mutations, or I/O
operations (such as container modifications, buffer-populating calls, or
assignments) inside `CHECK()` or `CHECK_*()` macros. Perform the operation in a
standalone statement beforehand and pass the resulting value to the check macro.

**Why.** Placing state-mutating operations inside assertion macros violates the
separation between program execution and invariant verification. It obscures
side effects, risks silent regressions if checks are converted to `DCHECK()` or
compiled out, and can cause unintended multiple evaluations in macro expansions.

## Examples

Bad:

```cpp
// Mutating state or populating out-buffers inside assertion macros:
CHECK_EQ(required_size, font_info->GetFontData(font_handle, 0, result));
CHECK(container.insert(value).second);
```

Good:

```cpp
// Perform side-effectful operations in a separate statement beforehand:
size_t actual_size = font_info->GetFontData(font_handle, 0, result);
CHECK_EQ(required_size, actual_size);

bool inserted = container.insert(value).second;
CHECK(inserted);
```
