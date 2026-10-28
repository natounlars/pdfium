---
name: pdfium/use-set-prefix-for-direct-mutators
description: When defining or refactoring methods that directly assign or replace a property or mask, name them Set<Property>() instead of Modify<Property>()
rubric: readability
severity: nit
---

**Rule.** Name methods that directly set, assign, or overwrite a property,
field, or bitmask Set<Property>() (or set_<property>() for inline accessors)
rather than Modify<Property>(). Reserve Modify... prefixes for operations that
perform incremental delta adjustments (such as adding and removing bitmask flags
or applying relative increments).

**Why.** Using Modify for direct assignment is misleading because callers and
readers expect Modify to perform incremental or delta mutations rather than
overwriting the entire value. Using standard Set naming accurately communicates
that the argument replaces the existing state.

## Examples

Bad:

```cpp
// Refactored from delta mutation (styles_added, styles_removed) to direct
// assignment, but retained misleading Modify prefix:
void ModifyStyles(Mask<WidgetStyle> styles) {
  styles_ = styles;
}

widget->ModifyStyles(WidgetStyle::kBorder);
```

Good:

```cpp
// Direct assignment uses Set prefix:
void SetStyles(Mask<WidgetStyle> styles) {
  styles_ = styles;
}

// Modify is reserved for incremental delta mutations:
void ModifyStyles(Mask<WidgetStyle> styles_added,
                  Mask<WidgetStyle> styles_removed) {
  styles_.Clear(styles_removed);
  styles_ |= styles_added;
}
```
