---
name: pdfium/document-non-obvious-intermediate-state-and-deferred-cleanup
description: When leaving objects or buffers in intermediate states or deferring RAII cleanup across multi-step operations, document the state invariant and finalization expectations in a comment.
rubric: readability
severity: nit
---

**Rule.** When an operation intentionally bypasses standard RAII cleanup or
leaves an object or buffer in an intermediate state across multi-step, paused,
or progressive execution paths (such as for performance optimization), add an
explanatory comment. Explicitly document why cleanup was deferred, what state
invariant holds, and which subsequent step or caller is responsible for final
cleanup and state restoration.

**Why.** Intermediate states and deferred cleanup break standard RAII
expectations and can easily be mistaken for leaks, uninitialized data, or
missing cleanup logic. Clarifying the invariant and the expected continuation
lifecycle prevents future maintainers from introducing duplicate cleanup passes
or inadvertently destroying shared intermediate state.

## Examples

Bad:

```cpp
int status = ToFPDFStatus(context->m_pRenderer->GetStatus());
if (status == FPDF_RENDER_TOBECONTINUED) {
  return FPDF_RENDER_TOBECONTINUED;
}
```

Good:

```cpp
int status = ToFPDFStatus(context->m_pRenderer->GetStatus());
if (status == FPDF_RENDER_TOBECONTINUED) {
  // Note that `pBitmap` remains pre-multiplied here across pause boundaries
  // so FPDF_RenderPage_Continue() can resume rendering without redundant
  // conversion cycles. FPDF_RenderPage_Continue() will call UnPreMultiply()
  // when rendering completes.
  return FPDF_RENDER_TOBECONTINUED;
}
```
