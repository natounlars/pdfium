---
name: pdfium/avoid-redundant-setter-calls-in-sequential-test-steps
description: When configuring test objects across sequential assertions or steps, omit redundant setter calls for properties already set and retained from earlier steps
rubric: readability
severity: nit
---

**Rule.** When testing an object across sequential assertions or sub-steps
within a test function, do not repeatedly invoke setters or reconfiguration
helpers for properties that retain their value from preceding steps. Mutate only
the specific properties or inputs being modified for each test step.

**Why.** Repeatedly calling setters with unchanged values across test steps adds
boilerplate noise, obscures which inputs and attributes are actually being
tested, and increases maintenance overhead.

## Examples

Bad:

```cpp
// Step 1: test left alignment with empty text.
vt.SetAlignment(CPVT_VariableText::Alignment::kLeft);
vt.SetText(L"");
vt.RearrangeAll();
EXPECT_EQ(0.0f, vt.GetTotalWidth());

// Step 2: test center alignment with empty text.
vt.SetAlignment(CPVT_VariableText::Alignment::kCenter);
vt.SetText(L"");  // Redundant: text is already empty from Step 1.
vt.RearrangeAll();
EXPECT_EQ(0.0f, vt.GetTotalWidth());
```

Good:

```cpp
// Step 1: test left alignment with empty text.
vt.SetAlignment(CPVT_VariableText::Alignment::kLeft);
vt.SetText(L"");
vt.RearrangeAll();
EXPECT_EQ(0.0f, vt.GetTotalWidth());

// Step 2: test center alignment with empty text.
vt.SetAlignment(CPVT_VariableText::Alignment::kCenter);
vt.RearrangeAll();
EXPECT_EQ(0.0f, vt.GetTotalWidth());
```
