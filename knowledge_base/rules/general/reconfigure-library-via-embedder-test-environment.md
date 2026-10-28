---
name: pdfium/reconfigure-library-via-embedder-test-environment
description: When reinitializing or modifying PDFium library configuration in embedder tests, bounce the library using EmbedderTestEnvironment::GetInstance() rather than manually calling FPDF_DestroyLibrary() and FPDF_InitLibraryWithConfig()
rubric: design
severity: should_fix
---

**Rule.** In embedder tests, do not manually duplicate FPDF_LIBRARY_CONFIG and
directly invoke FPDF_DestroyLibrary() or FPDF_InitLibraryWithConfig() to
reconfigure the library. Instead, update configuration options through
EmbedderTestEnvironment::GetInstance(), bounce the library via its TearDown()
and SetUp() methods, and restore previous configuration settings in test fixture
teardown.

**Why.** Manually re-initializing the library in test fixtures bypasses and
duplicates global test environment setup (such as font paths, font mappers, V8
isolates, and renderer configurations), risking inconsistent state, memory
leaks, and test pollution across subsequent test cases in the shared test suite.

## Examples

Bad:

```cpp
void SetUpBrotli(bool brotli = true, int version = 6) {
  CFX_GEModule* module = CFX_GEModule::Get();
  FPDF_LIBRARY_CONFIG config = {
      .version = version,
      .m_pUserFontPaths = module->GetUserFontPaths(),
  };
  FPDF_DestroyLibrary();
  FPDF_InitLibraryWithConfig(&config);
  EmbedderTestEnvironment::GetInstance()->InstallFontMapper();
}
```

Good:

```cpp
void SetUp() override {
  auto* env = EmbedderTestEnvironment::GetInstance();
  previous_brotli_ = env->GetBrotli();
  previous_version_ = env->GetVersion();
  env->TearDown();
  env->SetBrotli(true);
  env->SetVersion(6);
  env->SetUp();
  EmbedderTest::SetUp();
}
```
