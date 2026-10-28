---
name: pdfium/encapsulate-repetitive-guard-conditions-in-helpers
description: When passing arguments or calling helpers, encapsulate parameter validation, sentinel handling, and guard conditions in callees rather than duplicating checks in callers
rubric: design
severity: should_fix
---

**Rule.** Encapsulate parameter validation, bounds checks, sentinel handling
(such as negative or invalid indices), flag sanitization, configuration guards,
and identity/no-op conditions inside receiving callee methods or helpers rather
than performing or duplicating them across callers and wrapper layers. Callers
should invoke callees or helpers directly without redundant pre-call validity or
range checks (such as verifying bounds before calling AddNormal() or
AddCompressed(), or guarding calls that internally handle identity values like
MultiplyAlpha() with alpha == 1.0f). When invoking fallible methods that return
a boolean or optional status, branch directly on the return value instead of
duplicating preconditions at the call site. When multiple call sites perform
repetitive validation or prerequisite calculations, consolidate that logic
inside the helper function.

**Why.** Centralizing argument validation, flag sanitization, and execution
guards inside the callee maintains a single source of truth and guarantees
consistent enforcement across all present and future call sites. Duplicating
checks in callers or wrapper layers leaks internal constraints, creates
unnecessary maintenance overhead and code clutter, and risks logic drift or bugs
if validation limits change.

## Examples

Bad:

```cpp
// Caller/wrapper duplicates bounds, flag sanitization, or sentinel checks:
if (flags > kAllValidFlags) {
  flags = 0;
}
if (nExport < 0) {
  return WideString();
}
return widget->GetSelectExportText(nExport);

// Redundant pre-check before fallible callee that already validates:
if (obj_num <= kMaxObjectNumber) {
  cross_ref_table->AddNormal(obj_num, gen_num, false, obj_pos);
  ProcessStream();
}

// Redundant caller guard before helper or method handling identity no-ops:
if (m_Alpha != 1.0f) {
  bitmap->MultiplyAlpha(m_Alpha);
}
if (CFX_DefaultRenderDevice::SkiaIsDefaultRenderer()) {
  DebugVerifyDeviceIsPreMultiplied();
}
```

Good:

```cpp
// Callee encapsulates validation, flag sanitization, and sentinel handling:
WideString CPDFSDK_Widget::GetSelectExportText(int nIndex) const {
  if (nIndex < 0) {
    return WideString();
  }
  ...
}

// Caller delegates directly and branches on fallible boolean return value:
if (cross_ref_table->AddNormal(obj_num, gen_num, false, obj_pos)) {
  ProcessStream();
}

// Callee encapsulates identity checks and configuration guards; caller invokes directly:
bitmap->MultiplyAlpha(m_Alpha);  // MultiplyAlpha short-circuits alpha == 1.0f internally.
DebugVerifyDeviceIsPreMultiplied();  // Encapsulates SkiaIsDefaultRenderer() check.
```
