---
name: pdfium/avoid-redundant-loop-invariant-checks
description: When evaluating loop-invariant conditions or container emptiness inside a loop body, hoist the check outside the loop or assert caller preconditions with CHECK
rubric: readability
severity: should_fix
---

**Rule.** Do not perform loop-invariant condition, emptiness, or bounds checks
inside a loop body. Either hoist the condition check outside the loop to skip or
guard loop execution upfront, or assert required caller preconditions with CHECK
or DCHECK before entering the loop.

**Why.** Evaluating conditions that do not change across iterations inside every
loop pass adds unnecessary branching, misleadingly suggests that the state
mutates during iteration, and clutters the loop body. Asserting preconditions or
hoisting guards upfront makes loop invariants explicit and clarifies control
flow.

## Examples

Bad:

```cpp
// Bad: Checking loop-invariant span emptiness or size inside each iteration.
for (int32_t i = 0; i < lines_to_copy; ++i) {
  pdfium::span<uint32_t> dest = image->GetLine32(i).first(elems_to_copy);
  if (dest.empty()) {
    continue;
  }
  ProcessLine(dest);
}
```

Good:

```cpp
// Good: Enforce invariant with CHECK before loop or hoist the guard outside.
CHECK_GT(elems_to_copy, 0);
for (int32_t i = 0; i < lines_to_copy; ++i) {
  pdfium::span<uint32_t> dest = image->GetLine32(i).first(elems_to_copy);
  ProcessLine(dest);
}
```
