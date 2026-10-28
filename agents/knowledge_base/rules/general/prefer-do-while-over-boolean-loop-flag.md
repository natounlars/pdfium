---
name: pdfium/prefer-do-while-over-boolean-loop-flag
description: When a loop executes at least once and continuation depends on iteration state, use a do-while loop or direct condition rather than auxiliary boolean flags
rubric: readability
severity: should_fix
---

**Rule.** When a loop is guaranteed to execute at least once and its
continuation or termination condition depends on values updated during each
iteration, use a `do { ... } while (...)` loop or express conditions directly in
the loop construct rather than declaring auxiliary boolean flags (e.g.,
`should_continue`, `done`). Consolidate loop exit criteria directly in the
`while` clause to eliminate mutable state and make control flow explicit.

**Why.** Auxiliary boolean control flags initialized with dead values and
mutated inside the loop body introduce unnecessary mutable local state, split
condition logic across loop boundaries, and obscure entry and exit criteria. A
`do-while` loop directly communicates that the body executes at least once and
unifies termination criteria in a single clear condition.

## Examples

Bad:

```cpp
bool should_continue = false;
while (i < 64 || should_continue) {
  // ...
  ++i;
  should_continue = (i >= 64 && i < encrypted_output.back() + 32);
}
```

Good:

```cpp
do {
  // ...
  ++i;
} while (i < 64 || i - 32 < encrypted_output.back());
```
