---
name: pdfium/prefer-domain-names-over-old-and-new
description: When transforming or deriving data and streams, use descriptive domain names (like original and subsetted) instead of ambiguous relative names like old and new
rubric: readability
severity: nit
---

**Rule.** When transforming, deriving, or modifying data structures, streams, or
buffers, use descriptive domain- or state-specific variable names (such as
`original_*` and `subsetted_*`, `source_*` and `dest_*`, or `uncompressed_*` and
`compressed_*`). Avoid vague relative names like `old_*` and `new_*` (or bare
`old` and `new`) that obscure the domain role or lifecycle state of the data.

**Why.** Generic relative prefixes like `old` and `new` are ambiguous and easily
confused with newly allocated identifiers or temporal states (such as newly
allocated PDF object numbers `new_obj_nums`). Descriptive domain names clarify
the role and state of the data at each stage of processing.

## Examples

Bad:

```cpp
auto old_stream_acc = pdfium::MakeRetain<CPDF_StreamAcc>(font_stream);
old_stream_acc->LoadAllDataFiltered();
auto old_stream_span = old_stream_acc->GetSpan();

DataVector<uint8_t> new_font_data =
    GenerateFontSubset(doc, old_stream_span, used_gids);
auto new_stream = pdfium::MakeRetain<CPDF_Stream>(std::move(new_font_data));
```

Good:

```cpp
auto original_stream_acc = pdfium::MakeRetain<CPDF_StreamAcc>(font_stream);
original_stream_acc->LoadAllDataFiltered();
auto original_stream_span = original_stream_acc->GetSpan();

DataVector<uint8_t> subsetted_font_data =
    GenerateFontSubset(doc, original_stream_span, used_gids);
auto subsetted_stream =
    pdfium::MakeRetain<CPDF_Stream>(std::move(subsetted_font_data));
```
