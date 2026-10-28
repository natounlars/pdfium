---
name: pdfium/avoid-redundant-scope-prefixes-on-local-variables
description: When naming local variables, omit redundant scope prefixes like local_ or l_ and use concise, descriptive snake_case names without scope qualifiers
rubric: readability
severity: should_fix
---

**Rule.** Do not prefix local variable names with `local_` or encode variable
scope into names when no naming conflict exists. In Chromium and PDFium C++
style, member variables are already distinguished by trailing underscores
(`member_`), so local variables should use clean, descriptive `snake_case`
identifiers.

**Why.** Scope prefixes add visual noise and redundancy because C++ naming
conventions already distinguish member variables with a trailing underscore.
Local variables should be concise and descriptive without encoding scope
qualifiers.

## Examples

Bad:

```cpp
ScopedUBiDi local_bidi(
    ubidi_openSized(static_cast<int32_t>(utf16_text_.size()), 0, &status));
int local_count = CalculateCount();
```

Good:

```cpp
ScopedUBiDi bidi(
    ubidi_openSized(static_cast<int32_t>(utf16_text_.size()), 0, &status));
int count = CalculateCount();
```
