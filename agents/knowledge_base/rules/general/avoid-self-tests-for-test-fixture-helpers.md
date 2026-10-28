---
name: pdfium/avoid-self-tests-for-test-fixture-helpers
description: When adding test fixture helpers or harness utilities, avoid writing dedicated self-tests for fixture mechanics; exercise them directly in functional tests
rubric: design
severity: should_fix
---

**Rule.** Avoid writing dedicated self-tests for test fixture helpers, mock
delegates, or test harness infrastructure ('testing the test') when that
infrastructure is already exercised by actual functional tests. Rely on embedder
or unit tests that use the helpers to validate their lifecycle and behavior.

**Why.** Test fixtures and harness utilities are internal test infrastructure
rather than production features. Writing standalone tests to verify fixture
setup, teardown, or delegate destruction adds redundant test code and
maintenance burden without increasing production code coverage.

## Examples

Bad:

```cpp
// Bad: Dedicated test verifying the fixture's own delegate teardown mechanics.
class FPDFFormFillOwnedDelegateEmbedderTest : public EmbedderTest {};
TEST_F(FPDFFormFillOwnedDelegateEmbedderTest,
       OwnedDelegateDestroyedAfterDocumentClose) {
  auto& delegate = SetOwnedDelegate<EmbedderTestTimerHandlingDelegate>();
  EXPECT_TRUE(OpenDocument("simple.pdf"));
  CloseDocument();
  EXPECT_TRUE(delegate.was_destroyed());
}
```

Good:

```cpp
// Good: Exercise fixture helpers directly in functional feature tests.
TEST_F(CFWLEditEmbedderTest, TimerHandling) {
  auto& delegate = SetOwnedDelegate<EmbedderTestTimerHandlingDelegate>();
  ASSERT_TRUE(OpenDocument("xfa/email_recommended.pdf"));
  // Test functional PDF/form-fill behavior relying on the delegate.
}
```
