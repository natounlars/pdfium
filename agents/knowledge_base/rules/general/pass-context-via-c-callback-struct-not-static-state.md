---
name: pdfium/pass-context-via-c-callback-struct-not-static-state
description: When implementing C callback interfaces taking a struct pointer (like FPDF_SYSFONTINFO or FX_FILEAVAIL), pass tracking context via the struct instead of mutable static state
rubric: readability
severity: should_fix
---

**Rule.** When implementing or mocking C callback interfaces that receive a
pThis struct pointer (such as FPDF_SYSFONTINFO, FX_FILEAVAIL, FX_DOWNLOADHINTS,
FPDF_FILEWRITE, or FPDF_FORMFILLINFO), pass instance context, wrapped delegates,
and call-tracking data by embedding or subclassing the C interface struct and
casting pThis in callback trampolines. Do not use static helper functions,
static local variables, or global tracker state to hold context across
callbacks.

**Why.** C-style callback interfaces provide a pThis pointer specifically to
enable instance-specific state association. Relying on mutable static or global
state couples callbacks across tests, prevents concurrent or isolated
invocations, and risks test pollution or state leakage.

## Examples

Bad:

```cpp
struct FontCallbackTracker {
  FPDF_SYSFONTINFO* wrapped_font_info = nullptr;
  int enum_fonts_call_count = 0;
};

FontCallbackTracker& GetTracker() {
  static FontCallbackTracker tracker;
  return tracker;
}

void TrackingEnumFonts(FPDF_SYSFONTINFO* pThis, void* pMapper) {
  FontCallbackTracker& tracker = GetTracker();
  tracker.enum_fonts_call_count++;
  if (tracker.wrapped_font_info) {
    tracker.wrapped_font_info->EnumFonts(tracker.wrapped_font_info, pMapper);
  }
}
```

Good:

```cpp
struct TrackingFontInfo {
  FPDF_SYSFONTINFO base;
  FPDF_SYSFONTINFO* wrapped_font_info = nullptr;
  int* enum_fonts_call_count = nullptr;
};

void TrackingEnumFonts(FPDF_SYSFONTINFO* pThis, void* pMapper) {
  auto* tracking = reinterpret_cast<TrackingFontInfo*>(pThis);
  if (tracking->enum_fonts_call_count) {
    (*tracking->enum_fonts_call_count)++;
  }
  if (tracking->wrapped_font_info) {
    tracking->wrapped_font_info->EnumFonts(tracking->wrapped_font_info, pMapper);
  }
}
```
