---
name: pdfium/root-relative-gn-dependencies
description: When referencing shared root dependencies like //base or //third_party in GN build files, use root-relative labels (//...) instead of relative paths
rubric: correctness
severity: should_fix
---

**Rule.** In GN build files (`BUILD.gn` and `*.gni`), reference shared root
dependencies (such as `//base/...`, `//build/...`, `//testing/...`, or
`//third_party/...`) using root-relative labels starting with `//` instead of
relative paths (such as `../../base/...` or `../../third_party/...`). Use
relative paths only when referencing targets internal to PDFium.

**Why.** PDFium is built both standalone (where PDFium is the repository root)
and embedded within Chromium (at `//third_party/pdfium/`). Relative paths like
`../../base/...` or `../../third_party/...` resolve relative to the current
directory within PDFium rather than the workspace root, breaking dependency
resolution in Chromium checkouts. Root-relative labels starting with `//`
correctly resolve against the workspace root in both standalone and embedded
layouts.

## Examples

Bad:

```cpp
# In core/fxcrt/BUILD.gn or fxcodec/BUILD.gn
pdfium_source_set("fxcrt") {
  ...
  deps += [ "../../base/allocator/partition_allocator:partition_alloc" ]
}

pdfium_source_set("fxcodec") {
  sources = [ "brotli/brotli_decoder.cpp" ]
  deps = [ "../../third_party/brotli:dec" ]
}
```

Good:

```cpp
# In core/fxcrt/BUILD.gn or fxcodec/BUILD.gn
pdfium_source_set("fxcrt") {
  ...
  deps += [ "//base/allocator/partition_allocator:partition_alloc" ]
}

pdfium_source_set("fxcodec") {
  sources = [ "//third_party/brotli:dec" ]
  deps = [ "//third_party/brotli:dec" ]
}
```
