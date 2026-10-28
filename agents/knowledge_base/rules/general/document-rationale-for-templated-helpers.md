---
name: pdfium/document-rationale-for-templated-helpers
description: When templatizing helper functions to bridge inconsistent or legacy parameter types across callers, document the rationale explaining why a single concrete type is not used
rubric: readability
severity: nit
---

**Rule.** When defining a templated helper function to bridge inconsistent or
legacy parameter types across callers or external APIs, document the rationale
in a preceding comment explaining why templating is justified over using a
single concrete type.

**Why.** Templatizing helper functions introduces generic complexity and
potential code bloat. When templating is chosen specifically to accommodate
mixed caller types (such as differing integer representations across public
APIs) rather than true generic data handling, an explanatory comment clarifies
the design intent and prevents future maintainers from needlessly eliminating or
over-complicating the template.

## Examples

Bad:

```cpp
// TODO(crbug.com/42270941): Switch to concepts.
template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
UNSAFE_BUFFER_USAGE pdfium::span<char> SpanFromFPDFApiArgs(void* buffer,
                                                           T buflen);
```

Good:

```cpp
// Public APIs are not consistent w.r.t. the type used to represent buffer
// length, while internal code generally expects size_t. To get consistent
// behavior regardless of size type, templatize SpanFromFPDFApiArgs().
//
// TODO(crbug.com/42270941): Switch to concepts.
template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
UNSAFE_BUFFER_USAGE pdfium::span<char> SpanFromFPDFApiArgs(void* buffer,
                                                           T buflen);
```
