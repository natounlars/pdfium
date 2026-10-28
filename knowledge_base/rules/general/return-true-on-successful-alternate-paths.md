---
name: pdfium/return-true-on-successful-alternate-paths
description: When refactoring a function to return a boolean success status, ensure early returns on alternate successful execution paths return true rather than false
rubric: correctness
severity: blocking
---

**Rule.** When refactoring a function from void or implementing a function that
returns a boolean success status (bool or FPDF_BOOL), ensure that early returns
representing alternate or fast-path successful completions return true (or TRUE)
rather than false (or FALSE). Distinguish error or bailout returns from early
exits after successful work.

**Why.** Returning false from an alternate or early execution path that
completed successfully causes callers to treat successful operations as
failures, leading to incorrect error handling, unnecessary fallback attempts, or
premature aborts.

## Examples

Bad:

```cpp
if (!bNewBitmap && !bHasMask) {
  context->device_ = CFX_RenderDevice::CreateForWindowsDC(
      dc, render_data->GetPSFontTracker());
  if (!context->device_) {
    return false;
  }
  CPDFSDK_RenderPageWithContext(context, pPage, start_x, start_y, size_x,
                                size_y, rotate, flags,
                                /*color_scheme=*/nullptr,
                                /*need_to_restore=*/true, /*pause=*/nullptr);
  // Bug: returning false after successfully rendering via the alternate path.
  return false;
}
```

Good:

```cpp
if (!bNewBitmap && !bHasMask) {
  context->device_ = CFX_RenderDevice::CreateForWindowsDC(
      dc, render_data->GetPSFontTracker());
  if (!context->device_) {
    return false;
  }
  CPDFSDK_RenderPageWithContext(context, pPage, start_x, start_y, size_x,
                                size_y, rotate, flags,
                                /*color_scheme=*/nullptr,
                                /*need_to_restore=*/true, /*pause=*/nullptr);
  return true;
}
```
