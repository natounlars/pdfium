---
name: pdfium/prefer-initializer-list-for-string-concatenation
description: When concatenating `ByteStringView` or `WideStringView` instances into an owning string, use the `ByteString` or `WideString` initializer-list constructor instead of chaining `operator+`
rubric: readability
severity: blocking
---

**Rule.** When constructing an owning `ByteString` or `WideString` by
concatenating string views (`ByteStringView`, `WideStringView`), character
pointers, or string literals, use the `ByteString` or `WideString`
initializer-list constructor (e.g. `ByteString csFind({config, "State"});` or
`WideString ws({prefix, suffix});`) instead of chaining `operator+`. Avoid
creating intermediate string copies through repeated `+` operations when
combining multiple view or literal components.

**Why.** Using the `std::initializer_list` constructor (`ByteString({a, b,
...})`) computes the total length upfront and allocates the backing buffer once,
avoiding multiple intermediate allocations from chained `+` operators. It also
clearly communicates ownership transition from non-owning views to an owning
string object.

## Examples

Bad:

```cpp
// Bad: Chaining operator+ on string views creates intermediate copies
ByteString csFind = config + "State";
WideString wsHeader = L"[" + tag + L"]: " + message;
```

Good:

```cpp
// Good: Initializer list constructor allocates backing buffer in a single pass
ByteString csFind({config, "State"});
WideString wsHeader({L"[", tag, L"]: ", message});
```
