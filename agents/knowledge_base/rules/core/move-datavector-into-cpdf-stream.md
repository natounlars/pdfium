---
name: pdfium/core/move-datavector-into-cpdf-stream
description: When creating or populating a CPDF_Stream with dynamically generated data, produce a DataVector<uint8_t> and move it into MakeRetain<CPDF_Stream> to avoid buffer copies
rubric: safety
severity: should_fix
---

**Rule.** When generating or assembling byte buffer data to construct a
CPDF_Stream, produce a DataVector<uint8_t> and instantiate the stream via
pdfium::MakeRetain<CPDF_Stream>(std::move(data), std::move(dict)). Avoid passing
spans or std::vector when the caller generates or owns the buffer.

**Why.** CPDF_Stream internally stores in-memory stream data in a
DataVector<uint8_t>. Constructing CPDF_Stream from a span or std::vector
allocates and copies the buffer, whereas moving DataVector<uint8_t> and a
CPDF_Dictionary transfers ownership directly without unnecessary memory
allocations or data copies.

## Examples

Bad:

```cpp
std::vector<uint8_t> font_data = GenerateFontSubset(...);
auto stream = pdfium::MakeRetain<CPDF_Stream>(font_data);
stream->GetMutableDict()->SetNewFor<CPDF_Number>(
    "Length1", static_cast<int>(font_data.size()));
```

Good:

```cpp
DataVector<uint8_t> font_data = GenerateFontSubset(...);
auto font_dict = pdfium::MakeRetain<CPDF_Dictionary>();
font_dict->SetNewFor<CPDF_Number>(
    "Length1", static_cast<int>(font_data.size()));
auto stream = pdfium::MakeRetain<CPDF_Stream>(
    std::move(font_data), std::move(font_dict));
```
