---
name: pdfium/fpdfsdk/do-not-destroy-handles-passed-to-ownership-taking-apis
description: When passing handles to ownership-taking APIs like FPDFPage_InsertObject, release RAII scopers and never destroy failed handles, reclaiming ownership via reset() on removal
rubric: safety
severity: should_fix
---

**Rule.** When passing handles or RAII wrappers (such as ScopedFPDFPageObject)
to ownership-taking public FPDF functions (such as FPDFPage_InsertObject(),
FPDFPage_InsertObjectAtIndex(), or FPDFAnnot_AppendObject()), release ownership
via .release() into the call. Do not invoke destruction functions (such as
FPDFPageObj_Destroy()) or re-wrap/reuse handles after passing them, even when
the call fails or returns false. Conversely, when an object is removed from a
container via FPDFPage_RemoveObject(), ownership transfers back to the caller;
reclaim ownership with .reset() on the RAII wrapper to prevent leaks.

**Why.** Ownership-taking APIs assume responsibility for the handle's lifetime
and unconditionally free it on failure or container destruction. Retaining
scoper ownership without .release() triggers double-free bugs on test assertion
failures or scope exit, while manually destroying handles after failed insertion
causes double-frees. Reclaiming ownership via .reset() when removing objects
ensures the removed handle is freed on scope exit without leaks.

## Examples

Bad:

```cpp
// Bad: Retaining ownership in RAII wrapper when inserting into page.
ScopedFPDFPageObject red_rect(FPDFPageObj_CreateNewRect(10, 10, 20, 20));
FPDFPage_InsertObject(page.get(), red_rect.get());  // Double-free on exit or failure!
EXPECT_TRUE(FPDFPage_RemoveObject(page.get(), red_rect.get()));

// Bad: Destroying handle manually after insertion failure.
EXPECT_FALSE(FPDFPage_InsertObjectAtIndex(nullptr, img, 0));
FPDFPageObj_Destroy(img);  // Double-free: insertion failure already freed img.
```

Good:

```cpp
// Good: Release ownership into InsertObject, reclaim via reset() on RemoveObject.
ScopedFPDFPageObject red_rect_deleter(
    FPDFPageObj_CreateNewRect(10, 10, 20, 20));
FPDF_PAGEOBJECT red_rect = red_rect_deleter.get();
EXPECT_TRUE(FPDFPage_InsertObject(page.get(), red_rect_deleter.release()));
EXPECT_TRUE(FPDFPage_RemoveObject(page.get(), red_rect));
red_rect_deleter.reset(red_rect);

// Good: Ownership transferred to FPDFPage_InsertObjectAtIndex and freed on failure.
EXPECT_FALSE(FPDFPage_InsertObjectAtIndex(nullptr, img, 0));
```
