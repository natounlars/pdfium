---
name: pdfium/initialize-versioned-struct-fields-across-preprocessor-branc
description: When initializing versioned public API structs, ensure all fields up to the specified struct version are initialized across all preprocessor branches
rubric: correctness
severity: should_fix
---

**Rule.** When initializing versioned public API structs (such as
FPDF_LIBRARY_CONFIG, FPDF_FORMFILLINFO, or FPDF_SYSFONTINFO), ensure all struct
fields up to the specified version level are explicitly initialized across all
preprocessor #if/#else build configurations. If a field is conditionally set in
an #if branch, provide an #else fallback or zero-initialize the entire struct
upfront so uninitialized memory is never passed to the library.

**Why.** Specifying a version indicates to PDFium that all struct fields
introduced up to that version are populated and valid to read. Omitting #else
initialization branches for conditional fields leaves struct members
uninitialized in alternative build configurations, causing undefined behavior or
crashes when the library reads them.

## Examples

Bad:

```cpp
FPDF_LIBRARY_CONFIG config;
config.version = 6;
// ...
#ifdef PDF_ENABLE_BROTLI
config.m_BrotliEnabled = options.enable_brotli;
#endif
```

Good:

```cpp
FPDF_LIBRARY_CONFIG config = {};
config.version = 6;
// ...
#ifdef PDF_ENABLE_BROTLI
config.m_BrotliEnabled = options.enable_brotli;
#else
config.m_BrotliEnabled = false;
#endif
```
