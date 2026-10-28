---
name: pdfium/no-redundant-using-in-enclosing-namespace
description: When defining type aliases or using-declarations across nested, enclosing, or global scopes, avoid redundant imports and chained intermediate aliases; alias target types directly.
rubric: readability
severity: should_fix
---

**Rule.** Do not add redundant using-declarations or type aliases for symbols
already accessible from an enclosing namespace (such as `using Foo =
parent::Foo;` in a nested namespace). Additionally, avoid chained or layered
`using` type aliases across nested and outer or global scopes (such as defining
an intermediate alias inside a namespace and then re-aliasing it in the global
scope); alias the target class directly.

**Why.** Symbols from an enclosing namespace are already directly accessible in
nested and anonymous namespaces via standard C++ unqualified lookup. Layering
intermediate aliases across namespace boundaries introduces unnecessary
indirection and clutter without providing scoping or functional benefits.

## Examples

Bad:

```cpp
// Bad: Redundant alias for enclosing namespace symbol in anonymous namespace.
namespace fxcodec {
namespace {
using PngDecoderDelegate = fxcodec::PngDecoderDelegate;
using DecodedColorType = PngDecoderDelegate::DecodedColorType;
}  // namespace
}  // namespace fxcodec

// Bad: Chained/layered type alias across nested namespace and global scope.
namespace fxcodec {
class SkiaBmpDecoder {};
using BmpDecoder = SkiaBmpDecoder;
}  // namespace fxcodec
using BmpDecoder = fxcodec::BmpDecoder;
```

Good:

```cpp
// Good: Directly reference symbols from the enclosing scope.
namespace fxcodec {
namespace {
using DecodedColorType = PngDecoderDelegate::DecodedColorType;
}  // namespace
}  // namespace fxcodec

// Good: Alias the target class directly without intermediate layered aliases.
namespace fxcodec {
class SkiaBmpDecoder {};
}  // namespace fxcodec
using BmpDecoder = fxcodec::SkiaBmpDecoder;
```
