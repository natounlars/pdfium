---
name: pdfium/enforce-non-empty-before-accessing-back
description: When accessing the terminal element of a container or range via back() or *(end - 1), verify non-empty bounds with assertions or guards
rubric: safety
severity: nit
---

**Rule.** When accessing the last element of a container or range (such as
falling back to the final element when std::lower_bound returns end()),
explicitly verify that the range cannot be empty using static_assert, CHECK, or
early returns. Prefer container or span helper methods like .back() over raw
iterator or pointer arithmetic such as *(end - 1).

**Why.** Dereferencing *(end - 1) or invoking .back() on an empty container or
range causes out-of-bounds memory access and undefined behavior. Explicitly
validating non-emptiness guarantees memory safety, while .back() provides
clearer semantics and bounds assertions than raw iterator decrementing.

## Examples

Bad:

```cpp
auto it = std::lower_bound(span.begin(), span.end(), target_val);
if (it == span.end()) {
  return *(span.end() - 1);  // Unsafe if span is empty!
}
```

Good:

```cpp
CHECK(!span.empty());
auto it = std::lower_bound(span.begin(), span.end(), target_val);
if (it == span.end()) {
  return span.back();
}
```
