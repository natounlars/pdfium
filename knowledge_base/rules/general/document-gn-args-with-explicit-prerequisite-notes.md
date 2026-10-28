---
name: pdfium/document-gn-args-with-explicit-prerequisite-notes
description: When documenting GN build arguments in declare_args, summarize what the flag controls directly and document toolchain or library prerequisites in a separate 'Note that `<arg>` requires ...' sentence
rubric: readability
severity: nit
---

**Rule.** In GN build argument doc comments (`declare_args`), summarize what the
build argument itself controls in the opening description rather than conflating
underlying prerequisites into the first sentence. Document required toolchains,
graphics backends, or library dependencies in a separate trailing `'Note that
<arg> requires ...'` sentence.

**Why.** Conflating prerequisites (such as requiring Skia or Rust) into the
opening summary of a general build flag obscures what the flag itself controls
and creates inconsistent argument documentation across GN files.

## Examples

Bad:

```cpp
declare_args() {
  # Build PDFium with Skia's support for Rust-based PNG decoder and encoder.
  # If enabled, it drops the dependency on `libpng`.
  pdf_enable_rust_png = pdf_enable_rust_png_override
}
```

Good:

```cpp
declare_args() {
  # Build PDFium with Rust-based PNG decoder and encoder.
  # If enabled, it ensures that PDFium doesn't depend on `libpng`.
  # Note that `pdf_enable_rust_png` requires Skia and Rust support.
  pdf_enable_rust_png = pdf_enable_rust_png_override
}
```
