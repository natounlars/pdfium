---
name: pdfium/initialize-state-via-constructor-not-single-use-setters
description: When initializing objects with known state at construction, pass values directly as constructor parameters instead of introducing single-use setters called immediately afterward
rubric: readability
severity: nit
---

**Rule.** Pass known initial state directly as constructor parameters when
creating an object rather than introducing single-use setter methods called
immediately after construction. Keep the class API surface minimal and ensure
objects are fully initialized upon construction.

**Why.** Adding single-use setters invoked immediately after object construction
creates unnecessary mutability, forces two-step initialization, and widens the
class's public API surface for properties that should be immutable or
established at creation.

## Examples

Bad:

```cpp
word = CPVT_Word(pInfo->Word, pInfo->nCharset, ..., vt_->GetWordFontSize());
word.set_is_rtl(pInfo->is_rtl);
```

Good:

```cpp
word = CPVT_Word(pInfo->Word, pInfo->nCharset, ..., vt_->GetWordFontSize(),
                 pInfo->is_rtl);
```
