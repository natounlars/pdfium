---
name: pdfium/isolate-test-cleanup-in-teardown-not-setup
description: In GoogleTest test fixtures and setup helpers, isolate resource cleanup and environment resets in TearDown() rather than SetUp()
rubric: design
severity: should_fix
---

**Rule.** In GoogleTest test fixtures, helper methods, and test environments, do
not perform defensive resource cleanup, deallocation, or environment teardowns
during SetUp() or setup helper routines. Place all teardown, deallocation, and
environment resets exclusively in TearDown(), TearDownTestSuite(), or fixture
destructors, relying on a freshly initialized fixture per test.

**Why.** GoogleTest constructs a fresh fixture instance for each test and
guarantees that TearDown() executes upon test completion. Performing defensive
cleanup or environment resets during setup is redundant, conflates test
lifecycle phases, obscures initialization logic, and risks masking faulty
cleanup or leaking resources if tests fail early.

## Examples

Bad:

```cpp
class FontInfoEmbedderTest : public EmbedderTest {
 public:
  void SetupFontInfo() {
    // Bad: Defensive cleanup of prior state inside setup helper.
    if (wrapped_font_info_) {
      FPDF_SetSystemFontInfo(nullptr);
      FPDF_FreeDefaultSystemFontInfo(wrapped_font_info_);
      wrapped_font_info_ = nullptr;
    }
    wrapped_font_info_ = FPDF_GetDefaultSystemFontInfo();
    FPDF_SetSystemFontInfo(&tracking_font_info_.base);
  }

  void SetupVersion(int version) {
    // Bad: Teardown and reset logic executed inside setup helper.
    EmbedderTestEnvironment::GetInstance()->TearDown();
    EmbedderTestEnvironment::GetInstance()->SetUp();
    wrapped_font_info_ = FPDF_GetDefaultSystemFontInfo();
  }
};
```

Good:

```cpp
class FontInfoEmbedderTest : public EmbedderTest {
 public:
  void SetupFontInfo() {
    wrapped_font_info_ = FPDF_GetDefaultSystemFontInfo();
    FPDF_SetSystemFontInfo(&tracking_font_info_.base);
  }

  void SetupVersion(int version) {
    wrapped_font_info_ = FPDF_GetDefaultSystemFontInfo();
  }

  void TearDown() override {
    if (wrapped_font_info_) {
      FPDF_SetSystemFontInfo(nullptr);
      FPDF_FreeDefaultSystemFontInfo(wrapped_font_info_);
      wrapped_font_info_ = nullptr;
    }
    EmbedderTest::TearDown();
    // Good: Environment reset and cleanup belong in TearDown().
    EmbedderTestEnvironment::GetInstance()->TearDown();
    EmbedderTestEnvironment::GetInstance()->SetUp();
  }
};
```
