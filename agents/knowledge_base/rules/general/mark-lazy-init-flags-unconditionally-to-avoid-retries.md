---
name: pdfium/mark-lazy-init-flags-unconditionally-to-avoid-retries
description: When guarding lazy or one-time initialization with a boolean flag, mark the flag true unconditionally upon attempt to prevent repeated failing retries
rubric: correctness
severity: should_fix
---

**Rule.** In lazy or one-time initialization methods guarded by a boolean flag
(such as `loaded_` or `initialized_`), set the guard flag to `true`
unconditionally once initialization has been attempted. Do not assign the
boolean success of the fallible initialization call to the guard flag unless
retrying failed initialization on subsequent invocations is explicitly intended.

**Why.** Tying a one-time initialization guard flag to the boolean success of
the underlying operation leaves the flag false upon failure, causing subsequent
callers to repeatedly re-execute the failing initialization. Setting the guard
flag unconditionally ensures the operation runs at most once and avoids
unnecessary retry overhead or unexpected side effects.

## Examples

Bad:

```cpp
void FontMapper::LoadFonts() {
  if (!font_info_ || fonts_loaded_) {
    return;
  }
  // If EnumFonts() returns false, fonts_loaded_ remains false,
  // causing every subsequent call to retry the expensive enumeration.
  fonts_loaded_ = font_info_->EnumFonts(this);
}
```

Good:

```cpp
void FontMapper::LoadFonts() {
  if (!font_info_ || fonts_loaded_) {
    return;
  }
  font_info_->EnumFonts(this);
  // Mark as loaded unconditionally to avoid retrying after failure.
  fonts_loaded_ = true;
}
```
