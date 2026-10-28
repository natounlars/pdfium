---
name: pdfium/pdfium-gni/initialize-gn-build-args-with-overrides
description: When declaring configurable `pdf_*` build arguments in `pdfium.gni`, initialize them with `<arg_name>_override` from `build_overrides/pdfium.gni` and ensure experimental features default to `false`
rubric: design
severity: should_fix
---

**Rule.** In `pdfium.gni`, declare configurable `pdf_*` build arguments (e.g.
`pdf_enable_*`, `pdf_use_*`) in `declare_args()` initialized to
`<arg_name>_override` (defined in `//build_overrides/pdfium.gni`) rather than
hardcoding literal defaults. Define the corresponding default value in
`build_overrides/pdfium.gni`. Additionally, ensure experimental, unstandardized,
or unfinalized PDF specification features (such as experimental
decoders/filters) default to `false` (`pdf_enable_*_override = false`) so they
remain opt-in and disabled by default in production embedder builds.

**Why.** Downstream embedders (such as Chromium) provide their own
`build_overrides/pdfium.gni` to customize default build settings. Initializing
GN arguments with `*_override` variables allows embedders to adapt defaults
without modifying `pdfium.gni`. Defaulting experimental or unfinalized
specification features to `false` prevents rolling unstandardized behavior and
dependencies directly into embedders without an explicit opt-in or embedder
feature flag.

## Examples

Bad:

```cpp
# In pdfium.gni:
declare_args() {
  # Build PDFium with experimental Brotli compression support.
  pdf_enable_brotli = true

  # Hardcoded literal default without build override indirection.
  pdf_use_skia = false
}
```

Good:

```cpp
# In build_overrides/pdfium.gni:
pdf_enable_brotli_override = false
pdf_use_skia_override = false

# In pdfium.gni:
declare_args() {
  # Build PDFium with experimental Brotli compression support.
  pdf_enable_brotli = pdf_enable_brotli_override

  # Initialized via build override variable.
  pdf_use_skia = pdf_use_skia_override
}
```
