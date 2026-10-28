---
name: pdfium/omit-redundant-forwarding-overrides
description: When implementing derived classes or test fixtures, omit redundant virtual overrides or member variables that merely forward to base methods or mirror base default behavior
rubric: readability
severity: should_fix
---

**Rule.** Do not define redundant virtual method overrides (including test
fixture hooks like SetUp() or TearDown()) or unused member variables in derived
classes when they merely delegate to base class implementations or mirror
invariant default values already provided by the base class. Omit redundant
overrides and fields entirely, relying instead on C++ inheritance and virtual
dispatch.

**Why.** Virtual method calls automatically resolve to base class
implementations when not overridden. Redundant forwarding boilerplate (such as
`TearDown() { EmbedderTest::TearDown(); }`), duplicate base return values, or
member variables mirroring base defaults add unnecessary noise, bloat class
layouts, and increase maintenance overhead without altering behavior.

## Examples

Bad:

```cpp
// Test fixture with redundant forwarding override:
class MyEmbedderTest : public EmbedderTest {
 public:
  void TearDown() override {
    EmbedderTest::TearDown();
  }
};

// Derived class with redundant forwarding or default-mirroring overrides/members:
class CGdiDisplayDriver : public CGdiDeviceDriver {
 public:
  int GetPixelWidth() const override {
    return CGdiDeviceDriver::GetPixelWidth();
  }
  bool RenderCapSoftClip() const override { return render_cap_soft_clip_; }

 private:
  bool render_cap_soft_clip_ = false;  // Base class already returns false.
};
```

Good:

```cpp
// Redundant TearDown() omitted; inherited directly from EmbedderTest.
class MyEmbedderTest : public EmbedderTest {};

// Base class already provides GetPixelWidth() and default RenderCapSoftClip().
class CGdiDisplayDriver : public CGdiDeviceDriver {
 public:
  // Redundant overrides and fields omitted; inherited from base class.
};
```
