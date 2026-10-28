---
name: pdfium/split-precursor-changes-into-dedicated-cls
description: When performing refactorings or feature changes, split independent precursor cleanups into dedicated CLs, or explicitly document bundled incidental edits in the description
rubric: readability
severity: should_fix
---

**Rule.** Split out independent precursor cleanups, helper adjustments, bug
fixes, or type signature updates into separate, dedicated precursor CLs rather
than bundling them into a larger feature or refactoring change. When a CL
intentionally bundles incidental, secondary, or drive-by cleanups alongside the
primary change, explicitly describe the specific edits in the commit message
rather than leaving them unmentioned or vaguely noted.

**Why.** Isolating self-contained precursor changes keeps CLs focused,
simplifies code review, reduces regression risk, and enables independent
verification. When incidental edits or drive-by cleanups cannot be separated,
documenting them concretely in the description provides essential context for
reviewers and future git archaeology.

## Examples

Bad:

```cpp
// 1. Bundling an independent helper signature cleanup into a larger refactoring CL:
bool FlateCompress(unsigned char* dest_buf,
                   unsigned long* dest_size,
                   const unsigned char* src_buf,
                   unsigned long src_size) {
  return compress(dest_buf, dest_size, src_buf, src_size) == Z_OK;
}

// 2. Commit message omitting incidental changes or using vague summaries:
// "Mass convert memset() to FXSYS_memset()."
// "Fix some nits along the way."
```

Good:

```cpp
// 1. Land helper/type cleanups in a dedicated precursor CL first,
// keeping the larger refactoring CL focused on its primary objective.

// 2. Commit message explicitly detailing bundled incidental changes:
// "Mass convert memset() to FXSYS_memset().
// ...
// -- convert one fxcrt::Fill() missed in previous cl."
// "Along the way, replace conditional + NOTREACHED_NORETURN() with CHECK_EQ()."
```
