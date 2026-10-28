---
name: pdfium/document-why-adapter-limitations-do-not-impact-callers
description: When documenting intentional restrictions or unsupported features in an adapter or wrapper, explain why existing callers are unaffected and avoid the limitation
rubric: readability
severity: nit
---

**Rule.** When documenting an intentional restriction, unsupported capability,
or omitted feature in an adapter, wrapper, or interface, explain why existing
callers and usage are not impacted (such as why current workflows do not require
the omitted functionality). Clarify caller requirements or invariants so
reviewers and future maintainers can evaluate whether the limitation introduces
risk or blocks downstream callers.

**Why.** A comment noting that an adapter or component lacks support for a
capability without explaining caller requirements creates ambiguity over whether
current or transitive calls are broken. Stating why existing usage does not need
the omitted functionality assures maintainers that the limitation is benign and
documents the boundary conditions for future extensions.

## Examples

Bad:

```cpp
// This lack of support for seeking/rewinding requires avoiding calling any
// decoder APIs that may necessitate this functionality later (e.g. calling
// `GetFrameCount()` may attempt to read metadata of subsequent frames).
```

Good:

```cpp
// This lack of support for seeking/rewinding requires avoiding calling any
// decoder APIs that may necessitate this functionality later (e.g. calling
// `GetFrameCount()` may attempt to read metadata of subsequent frames).
// This is not an issue today, because PDFium only needs to decode the first
// (or only) image / animation frame.
```
