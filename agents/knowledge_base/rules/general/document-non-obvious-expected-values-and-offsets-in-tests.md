---
name: pdfium/document-non-obvious-expected-values-and-offsets-in-tests
description: When asserting non-obvious, asymmetric counts or values extracted at offsets/coordinates in tests, add explanatory comments clarifying format mechanics or input mappings
rubric: readability
severity: nit
---

**Rule.** In unit and embedder tests, when asserting on non-obvious, asymmetric,
or counter-intuitive counts, state values, or specific characters, tokens, and
byte slices extracted via indices, offsets, or coordinates, add clarifying
comments. Explain the underlying PDF format mechanics, test conditions, or how
the expected value maps back to the source input data structure, rather than
leaving bare assertions that require manual counting or reverse-engineering.

**Why.** Test assertions with unexpected or asymmetric values (such as expecting
multiple structural headers but only a single back-reference) or hardcoded
characters extracted at specific offsets appear puzzling to future maintainers.
Explanatory comments clarify test intent and document format mechanics without
requiring readers to manually count offsets or puzzle over unexpected counts.

## Examples

Bad:

```cpp
// Variant 1: Asymmetric or non-obvious structural counts without explanation
EXPECT_EQ(2u, count_occurrences(saved_content, "trailer"));
EXPECT_EQ(1u, count_occurrences(saved_content, "/Prev"));
EXPECT_EQ(2u, count_occurrences(saved_content, "startxref"));
EXPECT_EQ(2u, count_occurrences(saved_content, "%%EOF"));

// Variant 2: Bare hardcoded character extracted at an offset
EXPECT_EQ(1, FPDFText_GetBoundedText(textpage.get(), 41.0, 56.0, 82.0, 48.0,
                                     buffer, 1));
EXPECT_EQ('o', buffer[0]);
```

Good:

```cpp
// Variant 1: Document why the count is asymmetric (e.g. PDF incremental save mechanics)
EXPECT_EQ(2u, count_occurrences(saved_content, "trailer"));
// In incremental PDF saving, /Prev points to the previous xref table's offset.
// Since we are performing a single incremental save, only one /Prev entry is written.
EXPECT_EQ(1u, count_occurrences(saved_content, "/Prev"));
EXPECT_EQ(2u, count_occurrences(saved_content, "startxref"));
EXPECT_EQ(2u, count_occurrences(saved_content, "%%EOF"));

// Variant 2: Document how the offset maps back to the input string
EXPECT_EQ(1, FPDFText_GetBoundedText(textpage.get(), 41.0, 56.0, 82.0, 48.0,
                                     buffer, 1));
EXPECT_EQ('o', buffer[0]);  // 5th character in "hello".
```
