---
name: pdfium/maintain-structural-consistency-across-companion-tests
description: When writing companion tests modifying flags or state on shared fixtures, maintain consistent setup patterns such as retrieving and mutating bitflags
rubric: readability
severity: nit
---

**Rule.** When authoring companion or sibling test cases that exercise different
flag combinations, permutations, or configurations on a document fixture,
maintain consistent setup structure across all tests in the group. For example,
if companion tests retrieve pre-existing flags and apply bitwise modifications
(`flags |= FLAG`), do not overwrite flags directly with a single flag value in
sibling tests.

**Why.** Inconsistent setup patterns across companion tests make test logic
harder to compare and review, and can unintentionally introduce discrepancies in
pre-existing fixture attributes across related test cases.

## Examples

Bad:

```cpp
// In FlattenNoViewAnnotation:
EXPECT_TRUE(FPDFAnnot_SetFlags(annot.get(), FPDF_ANNOT_FLAG_NOVIEW));

// In companion test FlattenNoViewPrintAnnotation:
int flags = FPDFAnnot_GetFlags(annot.get());
flags |= FPDF_ANNOT_FLAG_NOVIEW | FPDF_ANNOT_FLAG_PRINT;
EXPECT_TRUE(FPDFAnnot_SetFlags(annot.get(), flags));
```

Good:

```cpp
// In FlattenNoViewAnnotation:
int flags = FPDFAnnot_GetFlags(annot.get());
flags |= FPDF_ANNOT_FLAG_NOVIEW;
EXPECT_TRUE(FPDFAnnot_SetFlags(annot.get(), flags));

// In companion test FlattenNoViewPrintAnnotation:
int flags = FPDFAnnot_GetFlags(annot.get());
flags |= FPDF_ANNOT_FLAG_NOVIEW | FPDF_ANNOT_FLAG_PRINT;
EXPECT_TRUE(FPDFAnnot_SetFlags(annot.get(), flags));
```
