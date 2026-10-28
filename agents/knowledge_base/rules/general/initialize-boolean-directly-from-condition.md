---
name: pdfium/initialize-boolean-directly-from-condition
description: When initializing or assigning boolean variables or fields from a condition, assign the boolean expression directly instead of setting false and conditionally assigning true
rubric: readability
severity: nit
---

**Rule.** Assign or initialize boolean variables and member fields directly from
the condition or property expression (e.g. 'var = condition;' or 'bool flag =
condition;'). Do not initialize or assign a boolean to 'false' and then
conditionally set it to 'true' within an 'if' block. For fallback computations
on false, branch on 'if (!flag)' after direct initialization.

**Why.** Directly assigning or initializing boolean expressions eliminates
redundant conditional branches, avoids unnecessary mutable state or two-step
assignments, and makes control flow clearer.

## Examples

Bad:

```cpp
// Assigning member fields or variables
render_cap_get_bits_ = false;
if (device_type_ == DeviceType::kDisplay) {
  render_cap_get_bits_ = true;
}

// Initializing local variables with fallback
bool use_interpolate = false;
if (options.bInterpolate) {
  use_interpolate = true;
} else {
  use_interpolate = CalculateFallback();
}
```

Good:

```cpp
// Assigning member fields or variables
render_cap_get_bits_ = device_type_ == DeviceType::kDisplay;

// Initializing local variables with fallback
bool use_interpolate = options.bInterpolate;
if (!use_interpolate) {
  use_interpolate = CalculateFallback();
}
```
