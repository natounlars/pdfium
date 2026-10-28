---
name: pdfium/use-auto-for-iterator-types
description: When declaring iterator local variables from container methods or standard algorithms, use auto rather than spelling out verbose iterator types
rubric: readability
severity: nit
---

**Rule.** When declaring local variables to store iterators (such as return
values from container .begin(), .end(), .find(), or algorithms like
std::lower_bound()), use auto instead of explicitly spelling out full container
iterator type signatures.

**Why.** Full container iterator type signatures (such as std::array<const
uint8_t, 25>::const_iterator or std::vector<std::unique_ptr<Item>>::iterator)
add visual noise and boilerplate without aiding readability or type safety.
Using auto keeps iterator variable declarations concise and resilient to
container type refactorings.

## Examples

Bad:

```cpp
std::array<const uint8_t, 25>::const_iterator it = std::lower_bound(
    font_span.begin(), font_span.end(), target_size);
```

Good:

```cpp
auto it = std::lower_bound(
    font_span.begin(), font_span.end(), target_size);
```
