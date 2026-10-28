---
name: pdfium/avoid-premature-early-exit-when-guarding-pointers
description: When guarding against null pointers, avoid early exits (break or return) if subsequent statements in scope must execute; conditionally guard only the dependent operations
rubric: correctness
severity: should_fix
---

**Rule.** When guarding against a null pointer or invalid state before
performing operations, do not exit early with `break`, `continue`, or `return`
if subsequent statements in the enclosing block, switch case, or function must
still execute or can independently handle null. Instead, conditionally enclose
only the dependent dereferencing operations within an `if (ptr)` block.

**Why.** Prematurely exiting a loop, switch case, or function via `break` or
`return` unintentionally skips downstream logic that is valid or designed to
handle null states, creating control-flow bugs.

## Examples

Bad:

```cpp
case Stage::kBreakBefore: {
  if (!layout_item_) {
    break;
  }
  for (auto& item : array_keep_items_) {
    layout_item_->RemoveChild(item);
    calculated_size.height -= item->s_size_.height;
  }
  // Subsequent statements in this case or function are unintentionally skipped.
  FinalizeStage();
  break;
}
```

Good:

```cpp
case Stage::kBreakBefore: {
  if (layout_item_) {
    for (auto& item : array_keep_items_) {
      layout_item_->RemoveChild(item);
      calculated_size.height -= item->s_size_.height;
    }
  }
  // Subsequent statements continue to execute normally.
  FinalizeStage();
  break;
}
```
