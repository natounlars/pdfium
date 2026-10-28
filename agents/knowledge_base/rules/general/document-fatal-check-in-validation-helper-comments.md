---
name: pdfium/document-fatal-check-in-validation-helper-comments
description: When documenting helper functions that enforce invariants by terminating execution with CHECK(), explicitly state CHECK() instead of ambiguous phrasing like Make sure
rubric: readability
severity: nit
---

**Rule.** When documenting validation or assertion helper functions that enforce
preconditions or invariants by fatally terminating execution (such as via
CHECK()), explicitly state CHECK() in the doc comment rather than ambiguous
phrasing like "Make sure...", "Ensure...", or "Validate...". Clarify the fatal
contract so callers understand that failure terminates execution rather than
handling errors gracefully.

**Why.** Phrasing like "Make sure foo is valid" or helper names like
Validate...() can mislead readers and callers into expecting graceful error
handling, sanitization, or status returns. Stating CHECK() directly in the
comment makes the crash-on-failure behavior explicit.

## Examples

Bad:

```cpp
// Make sure `bitmap` is not pre-multiplied, as PDFium does not take or hand out
// pre-multiplied bitmaps to the embedder.
void ValidateBitmapPremultiplyState(CFX_DIBitmap* bitmap);
```

Good:

```cpp
// CHECK() `bitmap` is not pre-multiplied, as PDFium does not take or hand out
// pre-multiplied bitmaps to the embedder.
void ValidateBitmapPremultiplyState(CFX_DIBitmap* bitmap);
```
