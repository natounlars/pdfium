---
name: pdfium/use-unsigned-literal-suffix-for-size-t
description: When passing integer literals as arguments or template parameters expecting size_t, StrictNumeric<size_t>, or unsigned types (such as span slicing), append the unsigned 'u' suffix
rubric: readability
severity: nit
---

**Rule.** When passing numeric integer literals as arguments or template
parameters to functions, constructors, templates, or span/container methods
expecting `size_t`, `StrictNumeric<size_t>`, or unsigned integer types (such as
`pdfium::span::subspan()`, `.first()`, `.last()`, `.split_at()`, `.at()`,
`.resize()`, or `.reserve()`), append the unsigned literal suffix `u` (e.g.,
`0u`, `1u`, `4u`, `16u`). Avoid passing unsuffixed signed integer literals to
unsigned parameters or template arguments.

**Why.** In C++, unsuffixed integer literals default to signed `int`. Passing
signed literals to functions, templates, or span operations expecting `size_t`,
`StrictNumeric<size_t>`, or other unsigned types can cause compilation failures,
trigger implicit signed-to-unsigned conversion warnings (`-Wsign-conversion`),
and obscure the unsigned nature of size, count, or offset parameters.

## Examples

Bad:

```cpp
// Passing unsuffixed signed integer literals to size_t and span methods.
pdfium::span<const uint8_t> header = raw.first(4);
pdfium::span<const uint8_t> payload = raw.subspan(4, 16);
auto fixed = raw.first<4>();
CRYPT_MD5Finish(&md5, pdfium::make_span(ukeybuf).first(16));
```

Good:

```cpp
// Explicit 'u' suffix matches size_t and unsigned parameter types.
pdfium::span<const uint8_t> header = raw.first(4u);
pdfium::span<const uint8_t> payload = raw.subspan(4u, 16u);
auto fixed = raw.first<4u>();
CRYPT_MD5Finish(&md5, pdfium::make_span(ukeybuf).first(16u));
```
