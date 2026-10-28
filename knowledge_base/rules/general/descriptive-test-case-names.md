---
name: pdfium/descriptive-test-case-names
description: When naming GoogleTest suites, fixtures, and tests, use PascalCase without underscores, omit redundant Test suffixes, retain class prefixes, and use descriptive, behavior-accurate names
rubric: readability
severity: should_fix
---

**Rule.** Do not include underscores in GoogleTest test suite, fixture, or test
case names (defined via TEST, TEST_F, TEST_P, TYPED_TEST, or FRIEND_TEST
macros), reserving underscores only for standard GoogleTest status prefixes such
as DISABLED_, FLAKY_, or MAYBE_. Write test names and bug references in
PascalCase/CamelCase (e.g. Bug123456, not BUG_123456). When testing C APIs, omit
C API underscores in test names rather than mirroring raw identifiers. When
creating fixture classes for prefixed types (e.g., CPDF_, CFX_, CPDFSDK_,
CXFA_), retain the prefix without underscores (e.g., CPDFSDKBAAnnotTest) rather
than stripping it entirely. Do not append redundant Test, _Test, or _test
suffixes to test case names. Additionally, use descriptive, behavior-focused
test names that clearly communicate the scenario, action, and expected outcome
(e.g., FlattenShouldRemoveAcroForm instead of vague nouns like AcroForm), and
ensure test names accurately reflect the parameters, flags, or configurations
exercised in the test body without contradicting them.

**Why.** GoogleTest concatenates test suite names and test case names with
underscores internally (and uses underscores to delimit status prefixes, typed
test generators, and parameter values). Underscores in suite or test names cause
symbol collisions and break command-line test filtering (--gtest_filter).
Retaining class prefixes without underscores prevents fixture collisions between
subsystems (e.g., CPDF_Font vs CFX_Font). Omitting redundant Test suffixes,
avoiding vague single-word nouns, and choosing accurate, behavior-oriented names
ensures test runner logs, failure reports, and suite summaries are clear,
self-explanatory, and not misleading when diagnosing regressions.

## Examples

Bad:

```cpp
// Bad: Underscores mirroring C API identifier or bug ID, and redundant '_Test' suffix.
TEST_F(FPDFStructTreeEmbedderTest, FPDF_StructElement_GetChildMarkedContentID) {}
TEST_F(CJX_ObjectEmbedderTest, DISABLED_BUG_1333298) {}
TEST_F(FPDFPPOEmbedderTest, XFAMovePage_Test) {}

// Bad: Stripping class prefix when removing underscores causes fixture collisions.
class BAAnnotTest : public EmbedderTest {};

// Bad: Vague single-word noun or misleading name contradicting flags in body.
TEST_F(FPDFFlattenEmbedderTest, AcroForm) {
  ASSERT_TRUE(OpenDocument("text_form.pdf"));
  EXPECT_TRUE(FPDF_Flatten(page(), FLAT_NORMALDISPLAY));
}
TEST_F(FPDFSaveWithFontSubsetEmbedderTest, SaveWithoutSubsetWithoutNewText) {
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_SUBSET_NEW_FONTS));
}
```

Good:

```cpp
// Good: PascalCase test name without underscores, omitting C API underscores.
TEST_F(FPDFStructTreeEmbedderTest, GetChildMarkedContentID) {}
TEST_F(CJX_ObjectEmbedderTest, DISABLED_Bug1333298) {}
TEST_F(FPDFPPOEmbedderTest, XFAMovePage) {}

// Good: Retains class prefix without underscores (CPDFSDK_BAAnnot -> CPDFSDKBAAnnotTest).
class CPDFSDKBAAnnotTest : public EmbedderTest {};

// Good: Descriptive behavior-focused name and accurate parameter description.
TEST_F(FPDFFlattenEmbedderTest, FlattenShouldRemoveAcroForm) {
  ASSERT_TRUE(OpenDocument("text_form.pdf"));
  EXPECT_TRUE(FPDF_Flatten(page(), FLAT_NORMALDISPLAY));
}
TEST_F(FPDFSaveWithFontSubsetEmbedderTest, SaveWithSubsetWithoutNewText) {
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_SUBSET_NEW_FONTS));
}
```
