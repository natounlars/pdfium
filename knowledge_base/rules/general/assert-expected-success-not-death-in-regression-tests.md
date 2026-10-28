---
name: pdfium/assert-expected-success-not-death-in-regression-tests
description: When writing tests for unfixed crashes, assert expected success and disable with DISABLED_ and a tracking TODO instead of ASSERT_DEATH, separating multiple reproducers into distinct tests
rubric: testing
severity: should_fix
---

**Rule.** When adding regression tests for known, pending, or unfixed bugs and
crashes, assert the expected correct or successful behavior (such as
ASSERT_TRUE(OpenDocument(...)) or checking valid return values) rather than
codifying crashing behavior with ASSERT_DEATH, EXPECT_DEATH, or
EXPECT_DEATH_IF_SUPPORTED. Disable the test using GoogleTest's DISABLED_ prefix
(or a MAYBE_ macro) and attach a tracking // TODO(crbug.com/<id>): comment
explaining when to re-enable it. Additionally, when multiple reproducer files or
failure cases exist for an issue, define each reproducer as a separate DISABLED_
test case rather than iterating over them in a single test loop.

**Why.** Regression tests should codify the intended working contract and
expected state of the software rather than enshrining broken or crashing
behavior as an expected outcome. ASSERT_DEATH spawns subprocesses to verify
intentional crash invariants (like CHECK or NOTREACHED), causing significant
execution overhead, slow or flaky tests, and requiring test logic rewrites when
fixes land. Using DISABLED_ with tracking TODOs allows tests for known bugs to
land safely without breaking CI, while isolating reproducers into distinct test
cases ensures each bug fix can be verified and re-enabled independently.

## Examples

Bad:

```cpp
// Bad: Codifies crashing behavior with ASSERT_DEATH and loops over multiple reproducers.
TEST_F(FPDFPPOEmbedderTest, Bug474670216) {
  static const char* kCrashingPDFs[] = {"bug_issue_1.pdf", "bug_issue_2.pdf"};
  for (const char* filename : kCrashingPDFs) {
    ASSERT_DEATH(OpenDocument(filename), "");
  }
}
```

Good:

```cpp
// Good: Asserts expected success, disabled per reproducer with tracking TODOs.
// TODO(crbug.com/474670216): Re-enable once fixed.
TEST_F(FPDFPPOEmbedderTest, DISABLED_Bug474670216_Issue1) {
  ASSERT_TRUE(OpenDocument("bug_issue_1.pdf"));
  ASSERT_TRUE(document());
}

// TODO(crbug.com/474670216): Re-enable once fixed.
TEST_F(FPDFPPOEmbedderTest, DISABLED_Bug474670216_Issue2) {
  ASSERT_TRUE(OpenDocument("bug_issue_2.pdf"));
  ASSERT_TRUE(document());
}
```
