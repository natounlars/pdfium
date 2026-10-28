---
name: pdfium/fpdfsdk/avoid-full-dib-loading-for-image-metadata
description: When querying image color space or metadata, read the dictionary directly and resolve via CPDF_DocPageData instead of loading a full CPDF_DIB
rubric: safety
severity: should_fix
---

**Rule.** When retrieving an image object's color space or metadata, do not
instantiate and decode a full bitmap (such as via CPDF_Image::CreateNewDIB() and
CPDF_DIB::StartLoadDIBBase()). Instead, inspect the image stream dictionary
directly (e.g. querying "ColorSpace") and resolve the object via
CPDF_DocPageData::GetColorSpace().

**Why.** Instantiating and loading a full CPDF_DIB invokes costly image
decompression and bitmap memory allocations. When only color space or profile
metadata is needed, resolving dictionary objects via CPDF_DocPageData retrieves
the necessary metadata without decoding image pixels.

## Examples

Bad:

```cpp
RetainPtr<CPDF_DIB> pSource = pImg->CreateNewDIB();
CPDF_DIB::LoadState ret = pSource->StartLoadDIBBase(
    false, nullptr, pPage->GetPageResources().Get(),
    false, CPDF_ColorSpace::Family::kUnknown, false, {0, 0});
RetainPtr<CPDF_ColorSpace> pColorSpace = pSource->GetColorSpace();
```

Good:

```cpp
const CPDF_Stream* pStream = pImg->GetStream();
RetainPtr<const CPDF_Dictionary> pStreamDict =
    pStream ? pStream->GetDict() : nullptr;
RetainPtr<const CPDF_Object> pCSObj =
    pStreamDict ? pStreamDict->GetDirectObjectFor("ColorSpace") : nullptr;
auto* pData = CPDF_DocPageData::FromDocument(pDocument);
RetainPtr<CPDF_ColorSpace> pColorSpace =
    pData ? pData->GetColorSpace(pCSObj.Get(), pPageResources) : nullptr;
```
