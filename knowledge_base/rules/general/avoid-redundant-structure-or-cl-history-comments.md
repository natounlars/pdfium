---
name: pdfium/avoid-redundant-structure-or-cl-history-comments
description: When writing inline comments, do not narrate self-explanatory code structure or cite past CL numbers and commit history for standard patterns
rubric: readability
severity: nit
---

**Rule.** Do not add redundant inline comments that merely narrate
self-explanatory code structure (such as explaining `{}` block scoping or
layout) or cite past CL numbers and commit history for standard patterns.
Reserve comments for explaining non-obvious logic, tricky edge cases, or
subsystem invariants.

**Why.** Self-explanatory structural patterns and standard idioms do not require
narration, and version control already tracks change history. Citing past CL
numbers or explaining obvious layout choices adds visual clutter without
clarifying code intent.

## Examples

Bad:

```cpp
TEST_F(FPDFEditEmbedderTest, SetFontSize) {
  // Multi-block layout follows the FPDFAnnot_SetFormFieldFlags CL
  // (131231): each { } block isolates one scenario. Page + text
  // object setup is shared; per-block setup stays inside the block
  // that needs it.
  ScopedFPDFPage page(FPDFPage_New(CreateNewDocument(), 0, 612, 792));
  {
    // Block 1: test font size change.
    FPDF_PAGEOBJECT text = FPDFPageObj_CreateTextObj(doc.get(), "Arial", 12.0f);
  }
}
```

Good:

```cpp
TEST_F(FPDFEditEmbedderTest, SetFontSize) {
  ScopedFPDFPage page(FPDFPage_New(CreateNewDocument(), 0, 612, 792));
  {
    FPDF_PAGEOBJECT text = FPDFPageObj_CreateTextObj(doc.get(), "Arial", 12.0f);
  }
}
```
