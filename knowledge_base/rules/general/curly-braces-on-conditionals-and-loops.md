---
name: pdfium/curly-braces-on-conditionals-and-loops
description: Always enclose conditional (if, else, if constexpr) and loop (for, while, do-while) bodies in curly braces ({}), even for single-line statements or early returns
rubric: readability
severity: should_fix
---

**Rule.** Always enclose conditional (`if`, `else`, `if constexpr`) and loop
(`for`, `while`, `do`, `do`-`while`) bodies in curly braces `{}`. Never omit
braces for single-statement bodies, single-line returns, breaks, continues, or
multi-line expressions and comments.

**Why.** Chromium and PDFium C++ style guidelines mandate curly braces on all
conditionals and loops. Universally enclosing bodies in braces eliminates
ambiguity regarding control-flow scope, prevents dangling-else bugs, maintains
visual consistency, and avoids defect injection during refactoring (such as
unintentionally executing newly added lines unconditionally).

## Examples

Bad:

```cpp
if (!page_object)
  return false;

if (!exponent.IsValid())
  // out-of-range
  return 0;

if (!UpdateNodesAndLimitsUponDeletion(pKid.Get(), pFind, csName,
                                      nLevel + 1))
  continue;

while (status == FXCODEC_STATUS::kDecodeToBeContinued)
  status = decoder->ContinueDecode();

for (const auto& item : items)
  ProcessItem(item);
```

Good:

```cpp
if (!page_object) {
  return false;
}

if (!exponent.IsValid()) {
  // out-of-range
  return 0;
}

if (!UpdateNodesAndLimitsUponDeletion(pKid.Get(), pFind, csName,
                                      nLevel + 1)) {
  continue;
}

while (status == FXCODEC_STATUS::kDecodeToBeContinued) {
  status = decoder->ContinueDecode();
}

for (const auto& item : items) {
  ProcessItem(item);
}
```
