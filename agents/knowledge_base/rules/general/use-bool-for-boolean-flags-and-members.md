---
name: pdfium/use-bool-for-boolean-flags-and-members
description: When declaring struct members, variables, or flags representing boolean states, use `bool` instead of `int` to avoid `static_cast<bool>` conversions
rubric: readability
severity: should_fix
---

**Rule.** When declaring struct or class data members, variables, and parameters
that represent boolean states or binary flags, type them as `bool` rather than
integer types (`int`, `int32_t`). Avoid using `int` for boolean flags and
eliminate unnecessary `static_cast<bool>` conversions when initializing boolean
fields or aggregate members.

**Why.** Using `int` for boolean flags is a legacy C-style anti-pattern that
obscures intent, disables compiler type checking for boolean logic, and forces
verbose `static_cast<bool>` casts at call sites and in aggregate initializers.

## Examples

Bad:

```cpp
struct PatchDrawer {
  int bNoPathSmooth;
};

const CFX_FillRenderOptions fill_options = {
    .fill_type = CFX_FillRenderOptions::FillType::kWinding,
    .aliased_path = static_cast<bool>(bNoPathSmooth),
    .full_cover = true,
};
```

Good:

```cpp
struct PatchDrawer {
  bool bNoPathSmooth = false;
};

const CFX_FillRenderOptions fill_options = {
    .fill_type = CFX_FillRenderOptions::FillType::kWinding,
    .aliased_path = bNoPathSmooth,
    .full_cover = true,
};
```
