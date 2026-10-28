---
name: pdfium/avoid-redundant-member-variables-held-by-owned-objects
description: When defining test fixtures or classes with owned helper objects, avoid storing duplicate member variables for resources the child object already holds
rubric: readability
severity: nit
---

**Rule.** Do not store redundant member variables or duplicate smart pointer
handles in a test fixture or class when an owned child object or helper already
holds and manages the reference. Initialize or access the resource directly
through the child object rather than mirroring the reference in the enclosing
class.

**Why.** Storing duplicate references across both the enclosing class or fixture
and an owned helper introduces redundant state, increases maintenance surface
area, and risks synchronization issues or confusion over ownership.

## Examples

Bad:

```cpp
class CFPFSkiaFontMgrTest : public ::testing::Test {
  void SetUp() override {
    dummy_face_ = CFX_Face::New(nullptr, std::move(stream), 0);
    font_mgr_.dummy_face_ = dummy_face_;
  }

 protected:
  RetainPtr<CFX_Face> dummy_face_;
  TestSkiaFontMgr font_mgr_;
};
```

Good:

```cpp
class CFPFSkiaFontMgrTest : public ::testing::Test {
  void SetUp() override {
    font_mgr_.dummy_face_ = CFX_Face::New(nullptr, std::move(stream), 0);
  }

 protected:
  TestSkiaFontMgr font_mgr_;
};
```
