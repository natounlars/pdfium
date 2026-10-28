---
name: pdfium/use-cpp-extension-and-out-of-line-helpers
description: When creating C++ source files or non-trivial helpers, use the .cpp file extension and define non-trivial or platform-conditional functions out-of-line in .cpp files
rubric: readability
severity: should_fix
---

**Rule.** In PDFium, use the .cpp file extension for all C++ implementation
files (unlike Chromium's .cc convention). Declare non-trivial,
platform-conditional (e.g. #if BUILDFLAG(...)), or static helper functions in
headers and define them out-of-line in a corresponding .cpp file rather than
defining them inline in .h files.

**Why.** PDFium standardizes on .cpp for C++ translation units across all
first-party modules. Defining non-trivial or platform-specific helpers in
implementation files keeps headers lean, prevents polluting header consumers
with platform-specific macros and dependencies, and avoids unnecessary code
bloat from inline definitions.

## Examples

Bad:

```cpp
// In header file (fwl_widgetdef.h):
static inline bool IsPlatformShortcutKey(Mask<XFA_FWL_KeyFlag> flags) {
#if BUILDFLAG(IS_APPLE)
  constexpr XFA_FWL_KeyFlag kEditingModifier = XFA_FWL_KeyFlag::kCommand;
#else
  constexpr XFA_FWL_KeyFlag kEditingModifier = XFA_FWL_KeyFlag::kCtrl;
#endif
  return !!(flags & kEditingModifier);
}
```

Good:

```cpp
// In header file (fwl_widgetdef.h):
bool IsPlatformShortcutKey(Mask<XFA_FWL_KeyFlag> flags);

// In implementation file (fwl_widgetdef.cpp - note .cpp extension):
bool IsPlatformShortcutKey(Mask<XFA_FWL_KeyFlag> flags) {
#if BUILDFLAG(IS_APPLE)
  constexpr XFA_FWL_KeyFlag kEditingModifier = XFA_FWL_KeyFlag::kCommand;
#else
  constexpr XFA_FWL_KeyFlag kEditingModifier = XFA_FWL_KeyFlag::kCtrl;
#endif
  return !!(flags & kEditingModifier);
}
```
