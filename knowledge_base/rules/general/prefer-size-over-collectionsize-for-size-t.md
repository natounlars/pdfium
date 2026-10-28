---
name: pdfium/prefer-size-over-collectionsize-for-size-t
description: When passing container sizes to standard library methods or APIs expecting size_t, call .size() directly instead of using fxcrt::CollectionSize<T>()
rubric: readability
severity: should_fix
---

**Rule.** Do not use `fxcrt::CollectionSize<T>()` when passing container lengths
or counts to STL methods, constructors, or APIs that expect `size_t` (such as
`reserve()`, `resize()`, or `span` methods); call `.size()` directly on the
container instead. Reserve `fxcrt::CollectionSize<T>()` strictly for interacting
with legacy or signed-integer interfaces that require checked conversion from
`size_t` to `int` or `int32_t`.

**Why.** `fxcrt::CollectionSize<T>()` performs checked casting via
`pdfium::checked_cast<T>()` to convert unsigned `size_t` container sizes to
signed integer types. Standard library containers and modern APIs already accept
`size_t`, so calling `CollectionSize` introduces redundant type conversions and
unnecessary checked-cast boilerplate.

## Examples

Bad:

```cpp
// Redundant CollectionSize when calling size_t STL / container methods
paragraph_text.reserve(fxcrt::CollectionSize<int32_t>(word_array_));
buffer.resize(fxcrt::CollectionSize<size_t>(items));
```

Good:

```cpp
// Call .size() directly for size_t parameters
paragraph_text.reserve(word_array_.size());
buffer.resize(items.size());
```
