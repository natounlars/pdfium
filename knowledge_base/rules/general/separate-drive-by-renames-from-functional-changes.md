---
name: pdfium/separate-drive-by-renames-from-functional-changes
description: When implementing features or bug fixes, avoid mixing drive-by renames, reformatting, comment edits, modernizations, or preparatory refactorings; isolate cleanups in dedicated CLs
rubric: change_scope
severity: should_fix
---

**Rule.** Do not bundle preparatory code refactorings, helper restructuring,
code modernizations (such as converting raw pointers to `pdfium::span` or
updating container types), algorithm rewrites, test reorganizations, drive-by
identifier/variable renames, or unrelated cosmetic reformatting and comment
edits into feature implementations or bug fixes. In legacy files with older
naming conventions (such as camelCase or Hungarian prefixes), maintain local
style consistency in targeted fixes and defer full-file modernizations to
dedicated cleanup CLs. Avoid reformatting or editing comments (e.g., TODOs) on
lines, statements, or tests that are otherwise untouched by the patch. Isolate
all preparatory refactorings, cleanups, reformatting, and comment revisions into
separate precursor CLs with appropriate tests.

**Why.** Bundling cleanups, legacy renames, algorithm rewrites, container
modernizations, or cosmetic reformatting with functional changes expands review
scope, creates noisy diffs, obscures behavioral logic and revision history in
git blame, complicates regression tracking and git bisection, increases merge
conflict risks, and forces reverting essential fixes if an incidental cleanup
causes a regression. Conversely, adopting modern styles on isolated lines of
legacy files introduces internal inconsistency.

## Examples

Bad:

```cpp
// Variant 1: Reformatting untouched call sites or modifying comments/TODOs in untouched tests:
CPDFSDK_RenderPageWithContext(context, pPage, start_x, start_y, size_x,
                              size_y, rotate, flags,
                              /*color_scheme=*/nullptr,
                              /*need_to_restore=*/true,
                              /*pause=*/nullptr);
// TODO(crbug.com/40643656): This should be 1.

// Variant 2: Mixing drive-by variable rename and modern snake_case into legacy bug fix:
ObservedPtr<CPWL_Wnd> this_observed(this);  // Mixing modern style into legacy camelCase
CPDF_FormField* form_field = GetFormField();  // Drive-by rename of pFormField

// Variant 3: Bundling test fixture refactoring into new feature tests:
class FPDFSaveEmbedderTest : public EmbedderTest {
  void RefactorSharedHelpers() { /* Bundled refactor */ }
};
TEST_F(FPDFSaveEmbedderTest, NewFeatureTest) { ... }
```

Good:

```cpp
// Variant 1: Keep existing formatting and comments on untouched call sites and tests:
CPDFSDK_RenderPageWithContext(context, pPage, start_x, start_y, size_x,
                              size_y, rotate, flags, /*color_scheme=*/nullptr,
                              /*need_to_restore=*/true,
                              /*pause=*/nullptr);
// TODO(crbug.com/40643656): FPDFText_CountChars() should return 1.

// Variant 2: Maintain local legacy style in bug fixes; modernize separately:
ObservedPtr<CPWL_Wnd> thisObserved(this);
CPDF_FormField* pFormField = GetFormField();
if (!pFormField) return false;

// Variant 3: Precursor CL isolates test fixture refactoring, modernization, or cleanups:
// Precursor CL: Refactor test helpers, reformat code, or modernize containers with tests.
// Follow-up CL: Implement scoped feature or bug fix.
```
