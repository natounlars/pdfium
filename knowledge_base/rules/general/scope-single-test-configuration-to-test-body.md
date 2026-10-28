---
name: pdfium/scope-single-test-configuration-to-test-body
description: When configuring test-specific state, delegates, or mocks used by only one test case, initialize them directly in the test body instead of fixture SetUp()
rubric: design
severity: should_fix
---

**Rule.** Do not configure test-specific dependencies, custom delegates, mocks,
or handlers in a test fixture's SetUp() method if they are only needed by a
single test case. Initialize and configure specialized dependencies directly
inside the specific TEST_F or TEST_P test body that requires them.

**Why.** Installing specialized test setup in a shared fixture's SetUp()
needlessly runs for all sibling tests in that fixture and often forces adding
awkward one-off accessor helpers to the fixture class. Scoping test-specific
setup to the individual test body isolates dependencies and keeps shared
fixtures clean.

## Examples

Bad:

```cpp
class CFWLEditEmbedderTest : public XFAJSEmbedderTest {
 protected:
  void SetUp() override {
    EmbedderTest::SetUp();
    SetOwnedDelegate<EmbedderTestTimerHandlingDelegate>();
  }
  EmbedderTestTimerHandlingDelegate& delegate() {
    return static_cast<EmbedderTestTimerHandlingDelegate&>(*GetDelegate());
  }
};

TEST_F(CFWLEditEmbedderTest, Trivial) {
  CreateAndInitializeFormPDF("xfa/email_recommended.pdf");
  ScopedPage page = LoadScopedPage(0);
  ASSERT_EQ(0u, delegate().GetAlerts().size());
}
```

Good:

```cpp
class CFWLEditEmbedderTest : public XFAJSEmbedderTest {
  // Shared fixture remains clean without single-test delegate setup.
};

TEST_F(CFWLEditEmbedderTest, Trivial) {
  auto& delegate = SetOwnedDelegate<EmbedderTestTimerHandlingDelegate>();
  CreateAndInitializeFormPDF("xfa/email_recommended.pdf");
  ScopedPage page = LoadScopedPage(0);
  ASSERT_EQ(0u, delegate.GetAlerts().size());
}
```
