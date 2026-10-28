---
name: pdfium/core/no-public-or-fpdfsdk-deps-in-core
description: When modifying core/ build files, DEPS, or source code, never depend on public/ headers or use FPDF_* types; translate in fpdfsdk/
rubric: design
severity: blocking
---

**Rule.** Do not add dependencies or public_deps on //public,
//:pdfium_public_headers, or //fpdfsdk in core/**/BUILD.gn, do not add +public
or +fpdfsdk to include_rules in core/**/DEPS files, do not #include headers from
public/ or fpdfsdk/ in core/, and do not use public API types (such as FPDF_*
enums or typedefs) within core/. Define internal types or enums within core/ and
perform translation between public and internal types in fpdfsdk/.

**Why.** The core/ directory contains internal engine implementation modules and
must not depend on the higher-level public API or SDK layers under PDFium's
layering rules. Keeping core/ decoupled from public/ ensures public API changes
do not leak into internal subsystems and maintains fpdfsdk/ as the sole bridging
layer.

## Examples

Bad:

```cpp
// In core/fxge/BUILD.gn:
pdfium_source_set("fxge") {
  sources = [ "skia/fx_skia_device.cpp" ]
  deps = [ "//skia" ]
  public_deps = [ "//:pdfium_public_headers" ]
}

// In core/fxge/cfx_defaultrenderdevice.h:
#include "public/fpdfview.h"

static void SetDefaultRenderer(FPDF_RENDERER_TYPE renderer_type);
```

Good:

```cpp
// In core/fxge/BUILD.gn:
pdfium_source_set("fxge") {
  sources = [ "skia/fx_skia_device.cpp" ]
  deps = [ "//skia" ]
}

// In core/fxge/cfx_defaultrenderdevice.h:
enum class RendererType {
  kAgg = 0,
  kSkia = 1,
};
static void SetDefaultRenderer(RendererType renderer_type);

// In fpdfsdk/fpdf_view.cpp:
CFX_DefaultRenderDevice::RendererType PublicToInternalRendererType(
    FPDF_RENDERER_TYPE public_type);
```
