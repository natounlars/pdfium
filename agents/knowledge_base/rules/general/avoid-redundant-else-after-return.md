---
name: pdfium/avoid-redundant-else-after-return
description: Omit redundant else or else if blocks when an if branch terminates unconditionally via return, break, continue, or throw to flatten control flow
rubric: readability
severity: nit
---

**Rule.** Do not use an `else` or `else if` block after an `if` branch that
unconditionally terminates control flow via `return`, `break`, `continue`, or
`throw`. Omit the redundant `else` and unindent subsequent statements into the
outer scope to flatten control flow, or use a concise ternary operator when
selecting between values.

**Why.** An `else` or `else if` block following an unconditional exit is
redundant because execution cannot fall through. Removing `else` and unnesting
the remaining code reduces indentation depth, flattens control flow, and
clarifies the primary execution path.

## Examples

Bad:

```cpp
// Variant 1: Redundant else after return
if (components > 3) {
  return DecodeAction::kConvertArgbToRgb;
} else {
  return DecodeAction::kUseRgb;
}

// Variant 2: Redundant else if after return
if (obj->GetObjNum() == obj_num) {
  array->RemoveAt(i);
  return true;
} else if (RemoveAnnotationFromFormField(obj->GetMutableDict(), obj_num)) {
  return true;
}
```

Good:

```cpp
// Variant 1: Flattened control flow
if (components > 3) {
  return DecodeAction::kConvertArgbToRgb;
}
return DecodeAction::kUseRgb;

// Variant 2: Independent check without else
if (obj->GetObjNum() == obj_num) {
  array->RemoveAt(i);
  return true;
}
if (RemoveAnnotationFromFormField(obj->GetMutableDict(), obj_num)) {
  return true;
}
```
