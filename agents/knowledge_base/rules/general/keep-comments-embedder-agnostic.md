---
name: pdfium/keep-comments-embedder-agnostic
description: When documenting API contracts, event routing, or system rationale in comments, refer to embedders generically instead of naming specific applications like Chrome
rubric: readability
severity: nit
---

**Rule.** Do not reference specific host or embedder applications (such as
Chrome, Chromium, Android, or LibreOffice) when writing code comments explaining
PDFium behavior, API contracts, input quirks, or event handling; refer to
embedders generically as "embedders" or "the embedder".

**Why.** PDFium is an independent library embedded across multiple host
environments (including Chromium, Android, LibreOffice, and server-side
conversion tools). Naming specific host applications in comments creates
misleading assumptions about PDFium's consumer scope, couples documentation to
specific host implementation details, and obscures multi-embedder requirements.

## Examples

Bad:

```cpp
// Edit shortcuts should not be handled by PDFium so that embedders, such as
// Chrome, can handle these shortcuts on platforms like macOS.

// Embedders (such as Chrome) may send an extra OnChar event for delete key
// presses, which PDFium must ignore.
```

Good:

```cpp
// Edit shortcuts should not be handled by PDFium so that embedders can handle
// these shortcuts on platforms like macOS.

// Embedders may send an extra OnChar event for delete key presses, which
// PDFium must ignore.
```
