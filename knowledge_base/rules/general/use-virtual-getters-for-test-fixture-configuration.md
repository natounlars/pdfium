---
name: pdfium/use-virtual-getters-for-test-fixture-configuration
description: When derived test fixtures customize configuration values during SetUp(), provide virtual getter methods in the base fixture rather than overriding SetUp()
rubric: design
severity: should_fix
---

**Rule.** In test fixture inheritance hierarchies where derived fixtures require
different configuration parameters during `SetUp()`, provide virtual getter
methods (e.g., `virtual bool GetFeatureEnabled()`) in the base fixture rather
than having derived classes override `SetUp()` to invoke custom setup helpers or
duplicate setup logic. In derived fixtures, override only the specific virtual
getters that differ.

**Why.** Using virtual getter methods centralizes the base fixture's `SetUp()`
and `TearDown()` lifecycle management and resource initialization in one place.
Subclasses only need to override small configuration accessors, preventing code
duplication, improper lifecycle ordering, and unnecessary setup helper
boilerplate.

## Examples

Bad:

```cpp
class FeatureEnabledTest : public EmbedderTest {
 public:
  void SetUpFeature(bool enabled, int version) {
    // Custom setup logic...
  }

 private:
  void SetUp() override { SetUpFeature(/*enabled=*/true, /*version=*/1); }
};

class FeatureDisabledTest : public FeatureEnabledTest {
 private:
  void SetUp() override { SetUpFeature(/*enabled=*/false, /*version=*/1); }
};
```

Good:

```cpp
class FeatureEnabledTest : public EmbedderTest {
 public:
  virtual bool GetFeatureEnabled() { return true; }
  virtual int GetVersion() { return 1; }

 private:
  void SetUp() override {
    // Centralized setup using GetFeatureEnabled() and GetVersion()...
    EmbedderTest::SetUp();
  }
};

class FeatureDisabledTest : public FeatureEnabledTest {
 public:
  bool GetFeatureEnabled() override { return false; }
};
```
