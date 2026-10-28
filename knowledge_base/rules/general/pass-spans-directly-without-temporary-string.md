---
name: pdfium/pass-spans-directly-without-temporary-string
description: When passing buffer data or stream spans to span-accepting functions, pass the span directly without creating intermediate ByteString or WideString allocations
rubric: safety
severity: should_fix
---

**Rule.** Do not construct intermediate string objects (such as ByteString or
WideString) merely to pass buffer or stream contents to an API that accepts a
span. Pass the span directly from the underlying buffer, stream, or accessor
(e.g. acc->GetSpan()).

**Why.** Constructing an intermediate ByteString or WideString allocates dynamic
heap memory and redundantly copies buffer contents. Passing the span directly
avoids unnecessary memory allocations and copies while preserving type safety.

## Examples

Bad:

```cpp
auto acc = pdfium::MakeRetain<CPDF_StreamAcc>(std::move(stream));
acc->LoadAllDataFiltered();
ByteString src_content_stream = ByteString(ByteStringView(acc->GetSpan()));
new_xobject->SetDataAndRemoveFilter(src_content_stream.unsigned_span());
```

Good:

```cpp
auto acc = pdfium::MakeRetain<CPDF_StreamAcc>(std::move(stream));
acc->LoadAllDataFiltered();
new_xobject->SetDataAndRemoveFilter(acc->GetSpan());
```
