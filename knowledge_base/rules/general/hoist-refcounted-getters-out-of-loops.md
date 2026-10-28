---
name: pdfium/hoist-refcounted-getters-out-of-loops
description: When accessing refcounted objects inside loops, hoist getter or method calls returning RetainPtr<T> or scoped_refptr<T> by value outside the loop to prevent refcount churn
rubric: safety
severity: should_fix
---

**Rule.** When accessing an unchanging refcounted object within a loop body,
hoist getter or method calls that return refcounted pointers (such as
RetainPtr<T> or scoped_refptr<T>) by value outside the loop into a local smart
pointer. Do not invoke by-value refcounted getters on each iteration when the
underlying object remains invariant.

**Why.** Calling a method that returns a refcounted smart pointer by value
inside a loop instantiates and destroys a temporary RetainPtr<T> or
scoped_refptr<T> on every iteration. This causes repeated reference count
increments and decrements (refcount churn), introducing unnecessary performance
overhead and atomic memory operations in hot loops.

## Examples

Bad:

```cpp
for (int row = 0; row < rect.Height(); ++row) {
  auto dest_scan =
      bitmap_device->GetBitmap()
          ->GetWritableScanlineAs<FX_BGRA_STRUCT<uint8_t>>(row);
  ProcessRow(dest_scan);
}
```

Good:

```cpp
RetainPtr<CFX_DIBitmap> dest_bitmap = bitmap_device->GetBitmap();
for (int row = 0; row < rect.Height(); ++row) {
  auto dest_scan =
      dest_bitmap->GetWritableScanlineAs<FX_BGRA_STRUCT<uint8_t>>(row);
  ProcessRow(dest_scan);
}
```
