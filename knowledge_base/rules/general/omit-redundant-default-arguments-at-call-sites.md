---
name: pdfium/omit-redundant-default-arguments-at-call-sites
description: When calling functions, methods, or constructors with default parameter values, omit passing redundant arguments that match the declared default values
rubric: readability
severity: nit
---

**Rule.** When invoking functions, methods, or constructors that declare default
parameter values (such as ByteString::Find(), WideString::Find(),
ByteStringView::Find(), or test helper functions), omit explicit arguments at
call sites that match those defaults (e.g., passing 0, false, nullptr, or "").
Rely directly on the declared default parameter values unless passing a
non-default value or required for overload disambiguation.

**Why.** Explicitly passing argument values that duplicate declared default
parameters adds unnecessary visual noise and boilerplate at call sites without
changing execution behavior. Relying on default arguments keeps call sites
concise, idiomatic, and centralized to the declaration's defaults.

## Examples

Bad:

```cpp
// Redundantly passing 0 when Find() defaults `start` to 0:
std::optional<size_t> pos =
    base_font_name.Find(subst_font_name.AsStringView(), 0);

// Redundantly passing defaults (e.g., page_index = 0, draw_annotations = true):
CompareBitmapWithExpectationSuffix(bitmap.get(), expectation_png_name, 0);
RenderPage(page, true, 0);
```

Good:

```cpp
// Omit redundant default argument at call site:
std::optional<size_t> pos =
    base_font_name.Find(subst_font_name.AsStringView());

// Rely on declared default parameter values:
CompareBitmapWithExpectationSuffix(bitmap.get(), expectation_png_name);
RenderPage(page);
```
