---
name: pdfium/document-wrapunique-private-constructor
description: When creating instances using WrapUnique(new ...) because the constructor is private, add a '// Private ctor.' comment explaining why make_unique is unused
rubric: readability
severity: nit
---

**Rule.** When using `pdfium::WrapUnique(new Class(...))` or
`base::WrapUnique(new Class(...))` in a factory method because the class has a
private or protected constructor, annotate the instantiation with a `// Private
ctor.` comment explaining why `std::make_unique` cannot be used.

**Why.** Project guidelines mandate using `std::make_unique` instead of bare
`new`, and forbid declaring `std::make_unique` as a friend to bypass constructor
access restrictions. Adding a `// Private ctor.` comment makes it immediately
obvious to readers and reviewers that bare `new` with `WrapUnique` is
intentional and necessary.

## Examples

Bad:

```cpp
// Bad: missing comment explaining why WrapUnique(new ...) is used instead of std::make_unique.
auto resolver =
    pdfium::WrapUnique(new CFX_BidiResolver(paragraph_text, direction));
```

Good:

```cpp
// Good: explains that the constructor is private, justifying WrapUnique(new ...).
// Private ctor.
auto resolver =
    pdfium::WrapUnique(new CFX_BidiResolver(paragraph_text, direction));
```
