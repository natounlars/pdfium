---
name: pdfium/name-span-variables-after-source-or-buffer
description: When declaring span or buffer view variables, name them descriptively after the underlying container or target buffer rather than generic action names
rubric: readability
severity: should_fix
---

**Rule.** Name span and buffer view variables descriptively after the underlying
container, string, or target buffer they view (such as `str_span`,
`buffer_span`, `url_span`, or `result_span`) rather than using generic or
action-oriented names like `copy_span` or `temp_span`. When refactoring removes
intermediate copies or variables, update the view variable's name to reflect the
remaining source object.

**Why.** Naming span views after the underlying data source or destination
buffer clarifies data provenance and lifetimes, avoiding confusing or misleading
names left behind after refactoring.

## Examples

Bad:

```cpp
ByteString str = textpage->GetPageText(start_index, char_count).ToUCS2LE();
auto copy_span = fxcrt::reinterpret_span<const unsigned short>(str.span());
fxcrt::Copy(copy_span, result_span);
```

Good:

```cpp
ByteString str = textpage->GetPageText(start_index, char_count).ToUCS2LE();
auto str_span = fxcrt::reinterpret_span<const unsigned short>(str.span());
fxcrt::Copy(str_span, result_span);
```
