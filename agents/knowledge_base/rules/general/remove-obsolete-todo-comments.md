---
name: pdfium/remove-obsolete-todo-comments
description: Remove or update obsolete TODO comments when resolving referenced tasks, while preserving unresolved tracking annotations across surrounding code refactorings
rubric: readability
severity: should_fix
---

**Rule.** When implementing features, fixing bugs, refactoring code, or enabling
tests that resolve a task described in an existing `TODO` or `FIXME` comment,
remove the obsolete comment or update it to reflect only remaining work in the
same CL. Conversely, when refactoring, modernizing, or restructuring surrounding
code without resolving the tracked task, preserve existing `TODO`, `FIXME`, and
bug-tracking comments (updating their placement or context if necessary) rather
than inadvertently dropping them.

**Why.** TODO and bug-tracking comments must accurately reflect the codebase's
state. Leaving obsolete TODO annotations after completing referenced work
misleads readers into believing tasks remain pending, whereas accidentally
deleting unresolved TODO comments during refactorings drops essential tracking
for technical debt, known limitations, and scheduled improvements.

## Examples

Bad:

```cpp
// 1. Obsolete TODO left after enabling a test or completing work:
// TODO(crbug.com/pdfium/11): Fix this test and enable.
TEST(fxge, SkiaStateText) {
  // Test implementation...
}

// 2. Unresolved TODO accidentally dropped during refactoring:
std::unique_ptr<CFX_RenderDevice> bitmap_device =
    CFX_RenderDevice::CreateForNewBitmap(rect.Width(), rect.Height(),
                                         FXDIB_Format::kBgra);
```

Good:

```cpp
// 1. Obsolete TODO removed upon completing referenced work:
TEST(fxge, SkiaStateText) {
  // Test implementation...
}

// 2. Unresolved TODO preserved during surrounding refactoring:
// TODO(crbug.com/42271020): Consider adding support for
// `FXDIB_Format::kBgraPremul`.
std::unique_ptr<CFX_RenderDevice> bitmap_device =
    CFX_RenderDevice::CreateForNewBitmap(rect.Width(), rect.Height(),
                                         FXDIB_Format::kBgra);
```
