---
name: pdfium/encapsulate-test-state-in-fixture-class
description: When managing mutable test state or environment backup values in tests, encapsulate them as fixture member variables instead of file-scope globals
rubric: readability
severity: nit
---

**Rule.** In unit and embedder tests, do not use file-scope or
anonymous-namespace global variables for mutable test state, setup flags, or
environment backup values. Encapsulate mutable state and setup/teardown helpers
as member variables and methods within the test fixture class (`testing::Test`
or `EmbedderTest` subclass).

**Why.** Mutable file-scope variables introduce shared global state across test
cases, risking cross-test contamination and memory leaks if not properly
restored, and preventing parallel test execution. Encapsulating state in fixture
members ensures each test run has its own isolated lifecycle.

## Examples

Bad:

```cpp
namespace {
bool old_brotli_;
int old_version_;

void SetUpBrotli(bool brotli = true, int version = 6) {
  auto* env = EmbedderTestEnvironment::GetInstance();
  old_brotli_ = env->GetBrotli();
  old_version_ = env->GetVersion();
  // ...
}
}  // namespace

class BrotliEmbedderTest : public EmbedderTest {};
```

Good:

```cpp
class BrotliEmbedderTest : public EmbedderTest {
 public:
  void SetUpBrotli(bool brotli = true, int version = 6) {
    auto* env = EmbedderTestEnvironment::GetInstance();
    old_brotli_ = env->GetBrotli();
    old_version_ = env->GetVersion();
    // ...
  }

 private:
  void SetUp() override { SetUpBrotli(); }
  void TearDown() override { /* restore old_brotli_, old_version_ */ }

  bool old_brotli_ = false;
  int old_version_ = 0;
};
```
