---
name: pdfium/advance-iterator-with-validated-lookahead
description: When advancing a container iterator in a loop that validates a lookahead iterator against end(), assign it = next_it instead of incrementing ++it
rubric: readability
severity: should_fix
---

**Rule.** When iterating through elements with a lookahead iterator that is
checked against the container's end() sentinel, advance the primary iterator by
assigning `it = next_it` instead of incrementing `++it`. Then update the
lookahead iterator with `next_it = std::next(it)`.

**Why.** Assigning the validated lookahead iterator directly to `it` explicitly
transfers the bounds-checked iterator position rather than relying on an
implicit increment, making it clear to readers and reviewers that `it` remains
valid before taking the subsequent `std::next(it)`.

## Examples

Bad:

```cpp
auto it = items.begin();
auto next_it = std::next(it);
while (next_it != items.end() && IsConsecutive(it, next_it)) {
  ++it;
  next_it = std::next(it);
}
```

Good:

```cpp
auto it = items.begin();
auto next_it = std::next(it);
while (next_it != items.end() && IsConsecutive(it, next_it)) {
  it = next_it;
  next_it = std::next(it);
}
```
