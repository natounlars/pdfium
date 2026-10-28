---
name: pdfium/core/determine-jpx-decode-action-from-colorspace-and-channels
description: When decoding JPX images, prioritize explicit PDF /ColorSpace over stream metadata, check colorspace and channels > 3, and validate metadata component counts against zero
rubric: correctness
severity: should_fix
---

**Rule.** When determining decode actions for JPEG 2000 (JPX) image streams,
prioritize explicit PDF /ColorSpace dictionary entries over embedded stream
metadata per the PDF specification. When determining decode actions from
embedded JPX metadata, check the image color space type (OPJ_COLOR_SPACE /
JpxImageInfo::colorspace) and channel count rather than raw component counts,
checking whether channels > 3 for sRGB with alpha or auxiliary components rather
than strictly checking for 4 channels. Additionally, when deriving component
counts from decoder metadata without an explicit PDF color space, validate that
the component count is non-zero and fail early (e.g. return nullptr) before
allocating buffers or calculating DIB formats.

**Why.** Per the PDF specification, explicit /ColorSpace entries in an image
dictionary take precedence over internal JPX stream color space metadata. In
addition, raw component counts in JPX streams do not necessarily correspond to
color channels (due to alpha channels or cmap tables), and checking channels > 3
ensures multi-channel streams with auxiliary components are properly converted.
Furthermore, helper functions querying decoder color space metadata return zero
for unsupported or unknown color spaces; failing to validate against zero leads
to invalid bitmap formats, buffer allocation bugs, or decoder crashes.

## Examples

Bad:

```cpp
// Bad: Conflating PDF ColorSpace with stream metadata instead of prioritizing it:
if (pdf_colorspace->CountComponents() == 1 &&
    jpx_info.colorspace == OPJ_CLRSPC_GRAY) {
  return JpxDecodeAction::kUseGray;
}

// Bad: Determining decode action purely by raw component count or exact == 4 check:
switch (jpx_info.components) {
  case 3:
    return JpxDecodeAction::kUseRgb;
  case 4:
    return JpxDecodeAction::kConvertArgbToRgb;
  default:
    return JpxDecodeAction::kDoNothing;
}

// Bad: Unvalidated component count derived from decoder metadata:
m_nComponents = GetComponentCountFromOpjColorSpace(image_info.colorspace);
FXDIB_Format format;
```

Good:

```cpp
// Good: Prioritizing explicit PDF ColorSpace entry:
if (pdf_colorspace ==
    CPDF_ColorSpace::GetStockCS(CPDF_ColorSpace::Family::kDeviceGray)) {
  DCHECK_EQ(1, pdf_colorspace->CountComponents());
  return JpxDecodeAction::kUseGray;
}

// Good: Check color space type and test channels > 3 for auxiliary/alpha channels:
switch (jpx_info.colorspace) {
  case OPJ_CLRSPC_SRGB:
    if (jpx_info.channels > 3) {
      return JpxDecodeAction::kConvertArgbToRgb;
    }
    return JpxDecodeAction::kUseRgb;
  case OPJ_CLRSPC_GRAY:
    return JpxDecodeAction::kUseGray;
  case OPJ_CLRSPC_CMYK:
    return JpxDecodeAction::kUseCmyk;
  default:
    return JpxDecodeAction::kDoNothing;
}

// Good: Fail early if decoder metadata yields zero components:
m_nComponents = GetComponentCountFromOpjColorSpace(image_info.colorspace);
if (m_nComponents == 0) {
  return nullptr;
}
FXDIB_Format format;
```
