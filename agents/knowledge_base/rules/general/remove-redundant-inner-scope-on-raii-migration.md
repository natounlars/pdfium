---
name: pdfium/remove-redundant-inner-scope-on-raii-migration
description: When refactoring manual resource cleanup to RAII or scoped wrappers, remove redundant inner scope blocks previously added to force destruction before teardown
rubric: readability
severity: nit
---

**Rule.** When refactoring code from manual resource cleanup to RAII or scoped
wrappers (such as ScopedEmbedderTestPage, ScopedFPDF*, or std::unique_ptr),
remove redundant inner scope blocks ({ ... }) that were only introduced to force
object destruction prior to explicit teardown calls (e.g. UnloadPage() or
CloseDocument()). Rely on C++ reverse declaration order at the enclosing scope
for automatic cleanup.

**Why.** Artificial inner scope blocks are often needed when resources are torn
down manually to ensure child objects destruct before explicit parent teardown
calls. Once enclosing resources use RAII wrappers, reverse destruction order at
scope exit guarantees proper cleanup automatically, rendering nested scope
blocks redundant syntactic noise.

## Examples

Bad:

```cpp
ScopedEmbedderTestPage page = LoadScopedPage(0);
ASSERT_TRUE(page);

{
  ScopedFPDFClipPath clip(FPDF_CreateClipPath(10.0f, 10.0f, 90.0f, 90.0f));
  ASSERT_TRUE(clip);
  FPDFPage_InsertClipPath(page.get(), clip.get());
}
```

Good:

```cpp
ScopedEmbedderTestPage page = LoadScopedPage(0);
ASSERT_TRUE(page);

ScopedFPDFClipPath clip(FPDF_CreateClipPath(10.0f, 10.0f, 90.0f, 90.0f));
ASSERT_TRUE(clip);
FPDFPage_InsertClipPath(page.get(), clip.get());
```
