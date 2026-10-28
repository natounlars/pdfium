---
name: pdfium/document-internal-to-public-enum-mapping-requirements
description: When commenting internal enums mirroring public API types (`FPDF_*`), state 1:1 mappings concisely, but describe directional mapping requirements accurately when conditionally compiled or subsetted
rubric: readability
severity: should_fix
---

**Rule.** When documenting internal enums or constants that correspond to public
API definitions (such as `FPDF_*` types), describe the relationship accurately
and concisely: state directly that they maintain a 1:1 mapping when the
relationship is strictly bijective. However, when internal variants are
conditionally compiled (e.g. `#ifdef`), transformed, or subsetted, accurately
describe the directional mapping requirement (e.g. that all public values must
map into internal definitions) rather than asserting an exact 1:1 mapping.

**Why.** Direct phrasing such as 'maintain a 1:1 mapping with <Type>' is concise
and clear for strict equivalents, but claiming a 1:1 bidirectional mapping is
misleading and inaccurate when build configurations or conditional compilation
omit internal variants present in the public API.

## Examples

Bad:

```cpp
// Bad: Verbose explanation when a strict 1:1 mapping exists.
// These values need to stay updated with respect to public type
// `FPDF_RENDERER_TYPE`, so that each of that type's values has an appropriate
// mapping to a value here.
enum class RendererType {
  kAgg = 0,
  kSkia = 1,
};

#if defined(_SKIA_SUPPORT_)
// Bad: Asserting a strict 1:1 mapping when variants are conditionally compiled.
// These values need to maintain a 1:1 mapping with the public type
// `FPDF_RENDERER_TYPE`.
enum class ConditionalRendererType {
  kAgg = 0,
  kSkia = 1,
};
#endif
```

Good:

```cpp
// Good: Concisely states exact 1:1 mapping for unconditional types.
// These values need to maintain a 1:1 mapping with the public type
// `FPDF_RENDERER_TYPE`.
enum class RendererType {
  kAgg = 0,
  kSkia = 1,
};

#if defined(_SKIA_SUPPORT_)
// Good: Accurately describes the requirement for conditionally compiled types.
// This internal definition of renderer types must stay updated with respect
// to the public definition of `FPDF_RENDERER_TYPE`, so that all public
// definition values can be mapped to a value in `ConditionalRendererType`.
enum class ConditionalRendererType {
  kAgg = 0,
  kSkia = 1,
};
#endif
```
