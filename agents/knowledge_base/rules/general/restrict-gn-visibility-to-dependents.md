---
name: pdfium/restrict-gn-visibility-to-dependents
description: When configuring target visibility in GN build files (BUILD.gn or *.gni), restrict visibility to actual dependent targets and prune obsolete entries
rubric: design
severity: nit
---

**Rule.** In GN build files (BUILD.gn, *.gni), restrict target `visibility`
lists to only the targets or directories that actively depend on the target. Do
not retain obsolete, unused, or overly permissive visibility entries (such as
stale subsystem or third-party paths) after refactoring build dependencies.

**Why.** Overly broad or stale visibility lists undermine modular encapsulation
and layering boundaries, risk unintended cross-subsystem dependencies, and leave
dead references in build configurations.

## Examples

Bad:

```cpp
source_set("skrifa_cxx_cpp") {
  sources = [ "skrifa_cxx.cpp" ]
  visibility = [
    ":*",
    "//skia:*",
  ]
}
```

Good:

```cpp
source_set("skrifa_cxx_cpp") {
  sources = [ "skrifa_cxx.cpp" ]
  visibility = [ ":*" ]
}
```
