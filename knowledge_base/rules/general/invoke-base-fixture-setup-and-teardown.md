---
name: pdfium/invoke-base-fixture-setup-and-teardown
description: When overriding SetUp() or TearDown() in test fixture subclasses, invoke the base fixture's SetUp() within SetUp() and TearDown() within TearDown()
rubric: correctness
severity: blocking
---

**Rule.** When overriding SetUp() or TearDown() in a test fixture subclass (such
as subclasses of EmbedderTest, FXGCUnitTest, or TestWithPageModule), invoke the
base fixture's BaseFixture::SetUp() inside SetUp() and BaseFixture::TearDown()
inside TearDown(). Do not call base SetUp() inside TearDown() or omit required
base fixture lifecycle calls.

**Why.** Omitting base SetUp() or placing it inside TearDown() leaves the base
fixture uninitialized when test cases execute. Conversely, omitting base
TearDown() leaks test state and environment resources across test cases in the
suite.

## Examples

Bad:

```cpp
class BrotliEmbedderTest : public EmbedderTest {
 public:
  void SetUp() override {
    SetUpBrotli();
    // Bad: missing EmbedderTest::SetUp() call before tests execute.
  }
  void TearDown() override {
    EmbedderTest::TearDown();
    RestoreBrotli();
    EmbedderTest::SetUp();  // Bad: base fixture SetUp() invoked in TearDown().
  }
};
```

Good:

```cpp
class BrotliEmbedderTest : public EmbedderTest {
 public:
  void SetUp() override {
    SetUpBrotli();
    EmbedderTest::SetUp();  // Good: base fixture initialized in SetUp().
  }
  void TearDown() override {
    EmbedderTest::TearDown();  // Good: base fixture cleaned up in TearDown().
    RestoreBrotli();
  }
};
```
