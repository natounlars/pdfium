---
name: pdfium/prefer-minimal-test-input-lengths
description: When constructing test inputs or typing text in unit and embedder tests, keep input lengths minimal to avoid long, noisy string assertions
rubric: readability
severity: nit
---

**Rule.** In unit and embedder tests, keep test input sizes and generated text
lengths minimal to verify the intended behavior. Avoid using arbitrarily large
character counts or input buffers that clutter assertion checks with long,
unwieldy expected string literals or risk accidental character set rollovers.

**Why.** Using minimal test inputs keeps test setup concise, highlights the
exact boundary conditions being tested, and prevents noisy, hard-to-read string
literals in EXPECT_* assertions. Smaller inputs also avoid unintended ASCII
rollover into punctuation or control characters when generating sequential text.

## Examples

Bad:

```cpp
// Arbitrarily large input generates unwieldy text and ASCII rollover.
TypeTextIntoTextField(50);

GetCPWLEdit()->SetSelection(0, -1);
EXPECT_EQ(L"ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqr",
          GetCPWLEdit()->GetSelectedText());
```

Good:

```cpp
// Minimal input cleanly exercises selection and keeps expectations clear.
TypeTextIntoTextField(13);

GetCPWLEdit()->SetSelection(0, -1);
EXPECT_EQ(L"ABCDEFGHIJKLM", GetCPWLEdit()->GetSelectedText());
```
