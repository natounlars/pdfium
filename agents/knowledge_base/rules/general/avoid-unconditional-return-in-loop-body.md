---
name: pdfium/avoid-unconditional-return-in-loop-body
description: When validating or processing items inside a loop, do not place an unconditional return inside the loop body; return after completing all iterations
rubric: correctness
severity: blocking
---

**Rule.** When iterating over a collection or sequence in a loop to process or
validate elements, do not place an unconditional success return statement inside
the loop body. Keep early returns for error or bailout conditions guarded by
conditionals, and return success only after the loop completes all iterations.

**Why.** An unconditional return statement placed directly in a loop body
terminates execution on the very first iteration, leaving all subsequent
elements unprocessed and silently skipping validation or state updates for the
rest of the collection.

## Examples

Bad:

```cpp
for (uint32_t i = 0; i < items.size(); ++i) {
  if (!ProcessItem(items[i])) {
    return false;
  }
  return true;  // Bug: exits loop on the first iteration.
}
```

Good:

```cpp
for (uint32_t i = 0; i < items.size(); ++i) {
  if (!ProcessItem(items[i])) {
    return false;
  }
}
return true;  // Returns success after all items are processed.
```
