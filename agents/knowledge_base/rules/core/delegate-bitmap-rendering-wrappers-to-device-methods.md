---
name: pdfium/core/delegate-bitmap-rendering-wrappers-to-device-methods
description: When implementing bitmap-taking rendering wrappers or convenience overloads, attach the bitmap to a render device and delegate directly to device-taking methods
rubric: design
severity: nit
---

**Rule.** When implementing bitmap-taking convenience wrappers or overloads
(such as `GetBackgroundToBitmap`), initialize and attach the bitmap to a render
device (`CFX_RenderDevice` or `CFX_DefaultRenderDevice`) and delegate directly
to the corresponding device-taking method (such as `GetBackgroundToDevice`). Do
not duplicate background filling, matrix transformations, or render pass
dispatch inside the bitmap wrapper.

**Why.** Delegating high-level wrapper methods directly to device-level
implementations avoids duplicating device initialization, background clears, and
rendering passes across multiple overloads, keeping core rendering logic
centralized and maintainable.

## Examples

Bad:

```cpp
void CPDF_RenderContext::GetBackgroundToBitmap(RetainPtr<CFX_DIBitmap> bitmap,
                                               const CPDF_PageObject* object,
                                               const CFX_Matrix& matrix) {
  CFX_DefaultRenderDevice device;
  device.Attach(std::move(bitmap));
  device.FillRect(FX_RECT(0, 0, device.GetWidth(), device.GetHeight()),
                  0xffffffff);
  Render(&device, object, /*pOptions=*/nullptr, &matrix);
}
```

Good:

```cpp
void CPDF_RenderContext::GetBackgroundToBitmap(RetainPtr<CFX_DIBitmap> bitmap,
                                               const CPDF_PageObject* object,
                                               const CFX_Matrix& matrix) {
  CFX_DefaultRenderDevice device;
  device.Attach(std::move(bitmap));
  GetBackgroundToDevice(&device, object, /*options=*/nullptr, matrix);
}
```
