---
name: pdfium/document-nullopt-vs-empty-container-semantics
description: When declaring APIs or members accepting std::optional spans or containers, document how std::nullopt differs semantically from an empty collection
rubric: readability
severity: nit
---

**Rule.** When an API, constructor, or class/struct member accepts or stores an
optional span or container (such as std::optional<pdfium::span<T>>,
std::optional<base::span<T>>, or std::optional<std::vector<T>>) where
std::nullopt carries different semantics from an empty collection, explicitly
document that distinction in a declaration comment. Clarify whether std::nullopt
triggers fallback or default values while an empty span or container explicitly
supplies zero elements or suppresses entries.

**Why.** An optional span or container introduces two distinct states
representing absence: std::nullopt and an empty collection. Without an
explanatory declaration comment, callers cannot determine from the C++ signature
alone whether std::nullopt falls back to default/system behavior while an empty
collection suppresses all elements, or why std::optional is used instead of a
non-optional span or container. Clear comments prevent callers from
inadvertently passing empty collections when expecting defaults, or passing
std::nullopt when intending zero elements.

## Examples

Bad:

```cpp
// Bad: Ambiguous whether nullopt and an empty span behave identically.
void Init(std::optional<pdfium::span<const char* const>> user_paths);

// Bad: Callers cannot tell whether nullopt falls back to defaults or behaves as an empty span.
static void Create(
    std::optional<pdfium::span<const char* const>> user_font_paths,
    RendererType renderer_type,
    CFX_FontMgr::FontBackend backend);
```

Good:

```cpp
// Good: Comment clarifies fallback for nullopt vs. explicit empty span.
// Uses system defaults when `user_paths` is nullopt; otherwise uses
// only the provided paths (which means using none when empty).
void Init(std::optional<pdfium::span<const char* const>> user_paths);

// Uses system defaults when `user_font_paths` is nullopt; otherwise uses
// only the provided paths (which uses none when the span is empty).
static void Create(
    std::optional<pdfium::span<const char* const>> user_font_paths,
    RendererType renderer_type,
    CFX_FontMgr::FontBackend backend);
```
