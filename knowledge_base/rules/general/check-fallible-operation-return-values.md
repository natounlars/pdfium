---
name: pdfium/check-fallible-operation-return-values
description: Check and propagate boolean status for fallible operations across helper call chains; define infallible functions as void without dummy status checks
rubric: correctness
severity: blocking
---

**Rule.** Always check and handle the return values of fallible operations (such
as ConvertFormat() or SyncInternalBitmaps()). When updating or refactoring
functions that invoke fallible operations (e.g. AddNormal() inside
ProcessCrossRefStreamEntry()), update intermediate helper return types from void
to bool (or std::optional<T>), explicitly return false (or std::nullopt) on all
failure and early-exit paths, propagate failure status up the call chain, and
consider annotating fallible functions with [[nodiscard]]. Conversely, if a
function, helper, or factory cannot fail and unconditionally produces a valid
result (e.g. CFX_AndroidFontInfo::Init() or InitWithWindowsDevice()), define its
return type as void (or return the object directly) rather than returning a
dummy bool status, and eliminate unreachable error branches.

**Why.** Ignoring return values or swallowing errors in void helpers allows
execution to proceed with uninitialized, corrupted, or out-of-sync state when
operations fail. Explicitly returning false and propagating status ensures
callers can handle errors gracefully. Conversely, returning dummy boolean
success flags or checking impossible null/failure conditions from infallible
helpers introduces dead code, misleads readers into expecting error handling,
and burdens callers with redundant checks.

## Examples

Bad:

```cpp
// Bad: Ignoring return value of fallible operation.
if (bpp == 24) {
  pBitmap->ConvertFormat(FXDIB_Format::kArgb);
}

// Bad: Void helper swallowing failure instead of propagating status.
void CPDF_Parser::ProcessCrossRefStreamEntry(...) {
  if (!cross_ref_table_->AddNormal(...)) {
    return;  // Fails to return false or propagate failure.
  }
}

// Bad: Infallible function returning dummy bool and checking impossible null.
bool CFX_RenderDevice::InitWithWindowsDevice(HDC hDC, CFX_PSFontTracker* tracker) {
  std::unique_ptr<RenderDeviceDriverIface> driver = CreateDriver(hDC, tracker);
  if (!driver) {
    return false;
  }
  SetDeviceDriver(std::move(driver));
  return true;
}
```

Good:

```cpp
// Good: Check fallible return value and handle failure.
if (bpp == 24 && !pBitmap->ConvertFormat(FXDIB_Format::kArgb)) {
  return false;
}

// Good: Helper updated to return bool and propagate failure status.
bool CPDF_Parser::ProcessCrossRefStreamEntry(...) {
  if (!cross_ref_table_->AddNormal(...)) {
    return false;
  }
  return true;
}

// Good: Define infallible helper as returning void with no dead checks.
void CFX_RenderDevice::InitWithWindowsDevice(HDC hDC, CFX_PSFontTracker* tracker) {
  std::unique_ptr<RenderDeviceDriverIface> driver = CreateDriver(hDC, tracker);
  SetDeviceDriver(std::move(driver));
}
```
