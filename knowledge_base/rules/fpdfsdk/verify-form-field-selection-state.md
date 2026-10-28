---
name: pdfium/fpdfsdk/verify-form-field-selection-state
description: In form field text editing tests, explicitly verify the selection state alongside field text assertions when non-empty text is present.
rubric: testing
severity: nit
---

**Rule.** In interactive form field text editing tests (such as undo, redo, or
text replacement), explicitly assert the selection state alongside field text
assertions whenever non-empty text is present. Omit selection assertions when
the field text has already been verified to be empty.

**Why.** Operations like undo, redo, and text insertion can alter or reset
selection independently of field text content. Explicitly asserting selection
state verifies that selections are properly cleared or updated and prevents
regressions in cursor/selection state machines.

## Examples

Bad:

```cpp
PerformRedo();
EXPECT_EQ(FocusedFieldText(), "UVW");

ScopedFPDFWideString text_to_insert = GetFPDFWideString(L"XYZ");
```

Good:

```cpp
PerformRedo();
EXPECT_EQ(FocusedFieldText(), "UVW");
EXPECT_EQ(Selection(), "");

ScopedFPDFWideString text_to_insert = GetFPDFWideString(L"XYZ");
```
