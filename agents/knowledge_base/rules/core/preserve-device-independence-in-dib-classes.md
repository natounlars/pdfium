---
name: pdfium/core/preserve-device-independence-in-dib-classes
description: When implementing or modifying Device-Independent Bitmap (DIB) classes, avoid passing device-specific dimensions; compute required scaling in higher-level callers instead
rubric: design
severity: should_fix
---

**Rule.** Do not pass device-specific parameters (such as device width, height,
or render target dimensions) into Device-Independent Bitmap (DIB) classes, or
perform device-dependent scaling calculations within them. Calculate
downsampling, reduction, or maximum size requirements in higher-level rendering
callers instead.

**Why.** DIB stands for Device-Independent Bitmap; coupling DIB classes with
device-specific parameters violates architectural layering and breaks the device
independence of bitmap abstractions.

## Examples

Bad:

```cpp
CPDF_DIB::LoadState CPDF_DIB::StartLoadDIBBase(
    bool bHasMask,
    const CPDF_Dictionary* pFormResources,
    const CPDF_Dictionary* pPageResources,
    bool bStdCS,
    CPDF_ColorSpace::Family GroupFamily,
    bool bLoadMask,
    uint32_t deviceWidth,
    uint32_t deviceHeight) {
  if (deviceWidth != 0 && deviceHeight != 0) {
    m_reduce = static_cast<uint8_t>(std::log2(std::max(
        1, std::min(GetWidth() / deviceWidth, GetHeight() / deviceHeight))));
  }
  // ...
}
```

Good:

```cpp
CPDF_DIB::LoadState CPDF_DIB::StartLoadDIBBase(
    bool bHasMask,
    const CPDF_Dictionary* pFormResources,
    const CPDF_Dictionary* pPageResources,
    bool bStdCS,
    CPDF_ColorSpace::Family GroupFamily,
    bool bLoadMask,
    const CFX_Size& max_size_required) {
  if (max_size_required.width != 0 && max_size_required.height != 0) {
    m_reduce = static_cast<uint8_t>(std::log2(std::max(
        1, std::min(GetWidth() / max_size_required.width,
                    GetHeight() / max_size_required.height))));
  }
  // ...
}
```
