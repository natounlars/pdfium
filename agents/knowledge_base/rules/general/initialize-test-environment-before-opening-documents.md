---
name: pdfium/initialize-test-environment-before-opening-documents
description: In embedder tests, configure the test environment and library in fixture SetUp() before calling OpenDocument() rather than reconfiguring in test bodies
rubric: correctness
severity: should_fix
---

**Rule.** In embedder tests, configure the test environment and library (such as
EmbedderTestEnvironment settings or codec/font features) in test fixture SetUp()
overrides before calling OpenDocument() or OpenDocumentLinearized(). Do not
perform library initialization or environment reconfiguration inside individual
test bodies or after documents are already open.

**Why.** Opening and parsing PDF documents depends on the library and
environment already being in the expected configuration state. Initializing or
reconfiguring the environment after OpenDocument() leaves the opened document in
an inconsistent state or risks double-initialization bugs, while encapsulating
setup and teardown in fixture methods ensures predictable test isolation across
the suite.

## Examples

Bad:

```cpp
// Bad: configuring library or test environment after opening document in test body.
TEST_F(BrotliEmbedderTest, SimpleBrotliWithText) {
  ASSERT_TRUE(OpenDocument("hello_world_brotli.pdf"));
  SetUpBrotli();
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
}
```

Good:

```cpp
// Good: configure environment in fixture SetUp() before OpenDocument().
class BrotliEnabledEmbedderTest : public EmbedderTest {
 public:
  void SetUp() override {
    SetUpBrotli();
    EmbedderTest::SetUp();
  }
};

TEST_F(BrotliEnabledEmbedderTest, SimpleBrotliWithText) {
  ASSERT_TRUE(OpenDocument("hello_world_brotli.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
}
```
