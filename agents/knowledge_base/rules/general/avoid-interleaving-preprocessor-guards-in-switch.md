---
name: pdfium/avoid-interleaving-preprocessor-guards-in-switch
description: 'When handling build-conditional enum values or configurations, avoid interleaving #if preprocessor guards across switch case labels; use distinct #if/#else blocks instead'
rubric: readability
severity: should_fix
---

**Rule.** Avoid interleaving #if preprocessor directives across switch case
labels to handle build-conditional enum values or fallthrough behavior. Instead,
structure the code using separate #if / #else blocks with explicit if conditions
or CHECK() / CHECK_EQ() assertions to keep control flow and validation clear
across configurations.

**Why.** Interleaving #if blocks across case labels obscures control flow, makes
fallthrough and default unreachable handling error-prone across different build
configurations, and complicates code maintenance.

## Examples

Bad:

```cpp
switch (public_type) {
  case FPDF_RENDERERTYPE_AGG:
#if defined(_SKIA_SUPPORT_)
  case FPDF_RENDERERTYPE_SKIA:
    CFX_DefaultRenderDevice::SetDefaultRenderer(
        public_type == FPDF_RENDERERTYPE_SKIA
            ? CFX_DefaultRenderDevice::RendererType::kSkia
            : CFX_DefaultRenderDevice::RendererType::kAgg);
#endif
    break;
  default:
    NOTREACHED();
}
```

Good:

```cpp
#if defined(_SKIA_SUPPORT_)
  if (public_type == FPDF_RENDERERTYPE_AGG ||
      public_type == FPDF_RENDERERTYPE_SKIA) {
    CFX_DefaultRenderDevice::SetDefaultRenderer(
        static_cast<CFX_DefaultRenderDevice::RendererType>(public_type));
    return;
  }
  CHECK(false);
#else
  CHECK_EQ(public_type, FPDF_RENDERERTYPE_AGG);
#endif
```
