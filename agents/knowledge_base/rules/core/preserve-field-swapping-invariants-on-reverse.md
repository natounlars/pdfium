---
name: pdfium/core/preserve-field-swapping-invariants-on-reverse
description: When refactoring manual element reversal loops to std::reverse or std::ranges::reverse, verify that the loop does not selectively preserve fields like indices
rubric: correctness
severity: should_fix
---

**Rule.** When replacing manual reversal or swap loops with std::reverse() or
std::ranges::reverse(), verify that the original loop did not selectively
preserve specific member fields (such as positional indices or metadata) by
swapping them back. If member fields must remain fixed while payload data is
reversed, maintain explicit member swaps or update the preserved fields after
the reversal.

**Why.** std::reverse() unconditionally swaps entire objects, which silently
overwrites and reverses positional indices, IDs, or other metadata that the
original loop intentionally kept invariant by swapping back.

## Examples

Bad:

```cpp
// Inadvertently swaps m_Index along with payload data
std::reverse(temp_char_list.begin() + start, temp_char_list.end());
```

Good:

```cpp
auto fwd = temp_char_list.begin() + start;
auto rev = temp_char_list.end() - 1;
for (; fwd < rev; ++fwd, --rev) {
  std::swap(*fwd, *rev);
  std::swap(fwd->m_Index, rev->m_Index);
}
```
