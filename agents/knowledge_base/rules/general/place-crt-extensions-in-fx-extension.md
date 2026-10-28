---
name: pdfium/place-crt-extensions-in-fx-extension
description: When implementing reusable CRT or platform extension utilities like date and time math, place them in core/fxcrt/fx_extension.{h,cpp} with FXSYS_ prefix instead of file-local helpers
rubric: design
severity: should_fix
---

**Rule.** Place reusable CRT and standard library extension utilities (such as
date/time calculations, character classifications, or numeric conversions) in
core/fxcrt/fx_extension.{h,cpp} using the FXSYS_ naming prefix rather than
implementing them as file-local static helpers in higher-level components or SDK
files. Accompany new extension functions with dedicated unit tests in
core/fxcrt/fx_extension_unittest.cpp.

**Why.** PDFium's foundational CRT layer in core/fxcrt provides shared,
platform-independent extensions to standard runtime utilities. Placing general
CRT utilities in fx_extension ensures they follow project-wide FXSYS_ naming
conventions, prevents duplicate reimplementations across subsystems, and allows
them to be directly exercised by focused unit tests.

## Examples

Bad:

```cpp
// In fpdfsdk/fpdf_editpage.cpp
int TimeZoneOffsetInMinutes(const tm& local_time, const tm& utc_time) {
  const int64_t day_offset =
      DaysSinceEpoch(local_time) - DaysSinceEpoch(utc_time);
  return static_cast<int>(day_offset * kMinutesPerDay +
                          (local_time.tm_hour - utc_time.tm_hour) *
                              kMinutesPerHour +
                          local_time.tm_min - utc_time.tm_min);
}
```

Good:

```cpp
// In core/fxcrt/fx_extension.h
int FXSYS_TimeZoneOffsetInMinutes(const tm& local_time, const tm& utc_time);

// In fpdfsdk/fpdf_editpage.cpp
const int offset_minutes =
    FXSYS_TimeZoneOffsetInMinutes(local_time, *utc_time);
```
