---
name: pdfium/convert-raw-value-to-enum-via-optional-helper
description: When converting raw integers or bytes to a scoped enum class, use a helper returning std::optional<EnumType> instead of to_underlying in case labels
rubric: readability
severity: should_fix
---

**Rule.** When converting raw integral values (such as stream bytes, status
codes, or serialized tags) to a scoped `enum class`, define a dedicated
conversion helper returning `std::optional<EnumType>` to validate input values.
Switch over the converted enum directly rather than matching raw integer values
against `fxcrt::to_underlying(Enum::kVal)` or cast expressions in `case` labels.

**Why.** A conversion helper returning `std::optional<EnumType>` centralizes
validation and invalid/unrecognized value handling at the boundary. Switching on
the strongly typed enum allows the compiler to enforce switch exhaustiveness and
eliminates repetitive `fxcrt::to_underlying()` or cast boilerplate in `case`
labels.

## Examples

Bad:

```cpp
// Bad: switching on raw integer with to_underlying in case labels.
switch (signature_byte) {
  case fxcrt::to_underlying(GifSignature::kExtension):
    SaveDecodingStatus(GifDecoderStatus::kExt);
    break;
  case fxcrt::to_underlying(GifSignature::kImage):
    SaveDecodingStatus(GifDecoderStatus::kImgInfo);
    break;
  case fxcrt::to_underlying(GifSignature::kTrailer):
    SaveDecodingStatus(GifDecoderStatus::kTail);
    break;
  default:
    return false;
}
```

Good:

```cpp
// Good: helper function returning std::optional<Enum> and switching on the enum.
std::optional<GifSignature> signature = GifSignatureFromByte(signature_byte);
if (!signature.has_value()) {
  return false;
}
switch (signature.value()) {
  case GifSignature::kExtension:
    SaveDecodingStatus(GifDecoderStatus::kExt);
    break;
  case GifSignature::kImage:
    SaveDecodingStatus(GifDecoderStatus::kImgInfo);
    break;
  case GifSignature::kTrailer:
    SaveDecodingStatus(GifDecoderStatus::kTail);
    break;
}
```
