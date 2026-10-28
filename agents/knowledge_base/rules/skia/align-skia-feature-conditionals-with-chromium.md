---
name: pdfium/skia/align-skia-feature-conditionals-with-chromium
description: When configuring Skia feature flags in GN build files, align platform conditionals with Chromium (e.g., !is_ios) rather than enumerating desktop OSes
rubric: correctness
severity: should_fix
---

**Rule.** In GN build configurations for Skia features (such as `skia/BUILD.gn`
and `skia/features.gni`), align platform conditionals with Chromium's Skia build
configuration (such as `!is_ios`) rather than enumerating individual desktop
platforms (`is_win || is_mac || ...`).

**Why.** Enumerating individual desktop platforms inadvertently excludes other
supported targets such as Android and diverges from Chromium's upstream Skia
build setup where features like Skia PDF generation are supported on all
platforms except iOS.

## Examples

Bad:

```cpp
skia_support_pdf =
    pdf_use_skia && (is_win || is_mac || is_linux || is_chromeos)
```

Good:

```cpp
skia_support_pdf = pdf_use_skia && !is_ios
```
