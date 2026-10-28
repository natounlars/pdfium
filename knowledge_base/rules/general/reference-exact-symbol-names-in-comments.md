---
name: pdfium/reference-exact-symbol-names-in-comments
description: In comments and TODOs, refer to symbols, enum constants, and build configurations by exact identifiers wrapped in backticks rather than ambiguous pronouns or shorthand
rubric: readability
severity: nit
---

**Rule.** In code comments, docstrings, and `TODO`s, refer to specific enum
constants, configuration flags, symbol identifiers, and build configurations by
their exact identifier names (e.g., `OPJ_CLRSPC_SRGB`, `FPDF_RENDERERTYPE_SKIA`)
rather than informal colloquial shorthand or ambiguous demonstrative pronouns
(such as 'this case' or 'this mode' around `#ifndef` preprocessor guards or
inverted conditionals). Wrap code symbol names in backticks (or file-appropriate
delimiters) to ensure clarity and enable cross-referencing.

**Why.** Colloquial prose descriptions (such as 'uses SRGB color space' or
'Skia') and ambiguous demonstrative pronouns (such as 'this case' inside
`#ifndef` blocks) make it uncertain whether a comment refers to an active
fallback, an excluded configuration, or a specific library constant when
multiple layers coexist. Using exact symbol names wrapped in delimiters provides
unambiguous context and enables automated code search and indexing tools.

## Examples

Bad:

```cpp
// Skia is valid to use only if it is included in build.
bool UseSkiaRenderer(FPDF_RENDERER_TYPE type);

#ifndef V8_ENABLE_SANDBOX
// TODO(crbug.com/1325244): support this case.
FPDF_EXPORT void* FPDF_CALLCONV FPDF_GetArrayBufferAllocatorSharedInstance();
#endif  // V8_ENABLE_SANDBOX

// Example: If a JPX image uses SRGB color space, the component count for
// this color space is 3.
```

Good:

```cpp
// `FPDF_RENDERERTYPE_SKIA` is valid to use only if it is included in the build.
bool UseSkiaRenderer(FPDF_RENDERER_TYPE type);

#ifndef V8_ENABLE_SANDBOX
// TODO(crbug.com/1325244): support the V8 sandbox configuration.
FPDF_EXPORT void* FPDF_CALLCONV FPDF_GetArrayBufferAllocatorSharedInstance();
#endif  // V8_ENABLE_SANDBOX

// Example: If a JPX image's color space type is `OPJ_CLRSPC_SRGB`, the
// component count for this color space is 3.
```
