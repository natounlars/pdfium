---
name: pdfium/public/increment-and-guard-versioned-public-structs
description: When expanding versioned public API structs, increment the version number, update Interface Version doc comments on callbacks, and guard internal access with version checks
rubric: readability
severity: should_fix
---

**Rule.** When adding fields or versions to a versioned public API struct (such
as FPDF_LIBRARY_CONFIG, FPDF_FORMFILLINFO, or FPDF_SYSFONTINFO), increment the
struct's version requirement (e.g. 'Version N - Experimental') for each
addition, update the struct and callback 'Interface Version:' doc comments to
indicate which versions apply (e.g. updating '1' to '1 and 2' for shared
callbacks), and guard internal implementation access by verifying
struct->version satisfies the requirement before reading new fields.

**Why.** PDFium embedders may pass struct buffers compiled against older public
headers, so internal code must guard access to newer fields by checking
struct->version >= N to prevent out-of-bounds reads into undersized buffers.
Explicitly updating 'Interface Version:' comments across struct callbacks
ensures embedders know which methods are shared across versions and which are
version-specific.

## Examples

Bad:

```cpp
// public/fpdf_sysfontinfo.h
// Version 1: Traditional behavior.
// Version 2: Per-request behavior.
int version;

// Interface Version:
//          1
void* (*MapFont)(struct _FPDF_SYSFONTINFO* pThis, ...);

// fpdfsdk/fpdf_view.cpp
if (config->version >= 3) {
  CFX_DefaultRenderDevice::SetDefaultRenderer(config->m_RendererType);
}
```

Good:

```cpp
// public/fpdf_sysfontinfo.h
// Version 1: Traditional behavior.
// Version 2: Per-request behavior.
int version;

// Interface Version:
//          1 and 2
void* (*MapFont)(struct _FPDF_SYSFONTINFO* pThis, ...);

// fpdfsdk/fpdf_view.cpp
if (config->version >= 4) {
  CFX_DefaultRenderDevice::SetDefaultRenderer(config->m_RendererType);
}
```
