---
name: pdfium/construct-in-place-with-emplace-back
description: When appending newly constructed elements to a container, pass constructor arguments directly to emplace_back instead of creating temporary objects with push_back
rubric: safety
severity: should_fix
---

**Rule.** When adding newly constructed elements to a container (such as
std::vector), pass constructor arguments directly to container.emplace_back(...)
rather than creating explicit temporary objects with push_back(T(...)) or
emplace_back(T(...)).

**Why.** Passing constructor arguments directly to emplace_back constructs the
element in place within container storage, avoiding unnecessary temporary object
creation and subsequent move or copy operations.

## Examples

Bad:

```cpp
m_NewLineRects.push_back(LineRect(linerange, rect));
items.emplace_back(Item(id, name));
```

Good:

```cpp
m_NewLineRects.emplace_back(linerange, rect);
items.emplace_back(id, name);
```
