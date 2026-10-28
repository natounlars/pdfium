---
name: pdfium/avoid-variable-declaration-in-if-at-scope-end
description: When declaring and checking a variable immediately before returning or exiting scope, declare it separately before the if check rather than inside the if condition
rubric: readability
severity: nit
---

**Rule.** Avoid declaring and initializing a variable inside an `if` condition
header when scope isolation provides no lifetime benefit, such as immediately
before returning from a function or exiting a block. Declare and initialize the
variable on a separate statement prior to the `if` check instead.

**Why.** Declaring complex types or long expressions inside `if (...)` headers
forces awkward multi-line indentation within condition parentheses. When the
variable naturally goes out of scope immediately after the conditional block,
scoping it inside the condition header adds formatting clutter without
meaningful lifetime protection.

## Examples

Bad:

```cpp
if (RetainPtr<const CPDF_Array> dash_array =
        border_style_dict->GetArrayFor("D")) {
  border_style_info.dash_pattern =
      CPVT_Dash(dash_array->GetIntegerAt(0), dash_array->GetIntegerAt(1),
                dash_array->GetIntegerAt(2));
}

return border_style_info;
```

Good:

```cpp
RetainPtr<const CPDF_Array> dash_array = border_style_dict->GetArrayFor("D");
if (dash_array) {
  border_style_info.dash_pattern =
      CPVT_Dash(dash_array->GetIntegerAt(0), dash_array->GetIntegerAt(1),
                dash_array->GetIntegerAt(2));
}

return border_style_info;
```
