---
name: pdfium/core/sync-appearance-stream-generation-counterparts
description: When modifying appearance stream generation in cpdf_generateap or cpdfsdk_appstream, synchronize text layout, coordinate math, and branching across both counterpart implementations
rubric: correctness
severity: should_fix
---

**Rule.** When modifying appearance stream generation logic (such as text
layout, font selection, matrix positioning, or coordinate offsets) in
core/fpdfdoc/cpdf_generateap.cpp or fpdfsdk/cpdfsdk_appstream.cpp, mirror all
branching and coordinate calculations across both counterpart implementations.
Do not add formatting adjustments, operator emission, or iterator handling to
one file without updating the other.

**Why.** PDFium maintains parallel appearance stream generators for core
annotations (CPDF_GenerateAP) and interactive form widgets (CPDFSDK_AppStream).
Leaving changes out of either counterpart implementation causes rendering
divergence between static and interactive appearances and risks leftover
experimental code.

## Examples

Bad:

```cpp
// In fpdfsdk/cpdfsdk_appstream.cpp:
if (has_word) {
  // ...
} else {
  CPVT_Line line;
  CHECK(pIterator->GetLine(line));
  ptNew = line.ptLine + ptOffset;
  if (ptNew != ptOld) {
    WritePoint(sEditStream, ptNew - ptOld) << " " << kMoveTextPositionOperator << "\n";
    ptOld = ptNew;
  }
}

// In counterpart core/fpdfdoc/cpdf_generateap.cpp:
if (has_word) {
  // ...
}
// Missing the else branch, causing visual divergence between counterpart implementations.
```

Good:

```cpp
// In fpdfsdk/cpdfsdk_appstream.cpp:
if (has_word) {
  // ...
}
oldplace = place;

// In counterpart core/fpdfdoc/cpdf_generateap.cpp:
if (has_word) {
  // ...
}
oldplace = place;
```
