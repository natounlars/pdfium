---
name: pdfium/prefer-ternary-for-simple-conditional-assignments
description: Prefer concise single-line ternary expressions for simple two-way assignments, container lookups (`it != end()`), and null-checked pointer returns; use standard `if` statements if multi-line
rubric: readability
severity: should_fix
---

**Rule.** Prefer a concise ternary operator over multi-line `if`/`else` or
`if`-return blocks for simple two-way conditional assignments, direct `const`
initializations, container lookups, and pointer null-checks:

1. **Conditional assignments**: For simple two-way assignments to a variable or array element, use a ternary operator. If the condition is non-trivial, extract it into a descriptive local `const bool` variable before evaluating the expression.
2. **Container lookups**: For `find()`, `lower_bound()`, or other container searches, use `it != container.end() ? value : fallback` (placing the positive condition and found element first) rather than pre-assigning a fallback and conditionally overwriting it in an `if` block or checking `it == container.end()`.
3. **Null-checked pointer returns**: In simple conversion or getter helper functions, use `return ptr ? ptr->getter() : nullptr;` rather than multi-line `if (!ptr)` return blocks.
4. **Multi-line expressions**: Avoid multi-line ternary operators. Use a standard `if` statement with default or direct initialization when the condition or branches span multiple lines.

**Why.** Using concise ternary operators avoids boilerplate control flow,
enables `const` variable initialization, flattens branch-and-return logic, and
keeps simple getter/conversion helpers clean. Ordering the positive condition
(`it != container.end()`) first ensures consistency across the codebase with the
valid path preceding the fallback. Conversely, avoiding multi-line ternary
expressions preserves readability when conditions or branches are complex.

## Examples

Bad:

```cpp
// Bad: Multi-line if-else for simple two-way assignment:
if (condition) {
  dst_row[x] = color1;
} else {
  dst_row[x] = color0;
}

// Bad: Assigning default and conditionally overwriting, or checking it == end():
const CPDF_Object* obj_to_write = obj.Get();
auto it = font_obj_overrides.find(objnum);
if (it != font_obj_overrides.end()) {
  obj_to_write = it->second.Get();
}

// Bad: Multi-line if-return for simple null-checked member access:
if (!form_object) {
  return nullptr;
}
return form_object->form();
```

Good:

```cpp
// Good: Concise ternary with extracted condition if non-trivial:
const bool use_color1 = src_row[x / 8] & (1 << (7 - x % 8));
dst_row[x] = use_color1 ? color1 : color0;

// Good: Direct const initialization using positive it != end() lookup:
auto it = font_obj_overrides.find(objnum);
const CPDF_Object* obj_to_write =
    it != font_obj_overrides.end() ? it->second.Get() : obj.Get();

// Good: Concise ternary return for pointer null-check:
return form_object ? form_object->form() : nullptr;

// Good: Standard if-statement when condition or branches span multiple lines:
SkSamplingOptions sampling_options;
if (options.bInterpolateBilinear ||
    CStretchEngine::UseInterpolateBilinear(options, dest_width, dest_height,
                                           width, height)) {
  sampling_options =
      SkSamplingOptions(SkFilterMode::kLinear, SkMipmapMode::kLinear);
}
```
