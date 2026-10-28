---
name: pdfium/avoid-unrelated-drive-by-edits
description: When creating CLs, keep changes strictly scoped, defer complex refactorings, and explicitly summarize all notable refactorings, optimizations, secondary cleanups, or code provenance in the description
rubric: readability
severity: should_fix
---

**Rule.** Keep CLs strictly scoped to their intended fix, feature, or utility,
avoiding unrelated drive-by edits and deferring complex call-site refactorings
to separate follow-on changes. In the CL description, provide a complete summary
of all notable refactoring actions and call-site optimizations (such as
eliminating redundant calculations by caching results), and explicitly document
any secondary cleanups, code provenance, or upstream change links.

**Why.** Drive-by edits and unrelated whitespace changes create diff noise and
obscure functional changes during review, while bundling high-risk refactorings
inflates review complexity and blast radius. Accurately summarizing all
refactoring steps, optimizations, secondary cleanups, and upstream provenance in
the CL description ensures the commit log accounts for all modifications,
clarifies author intent, and preserves historical lineage for future code
archaeology.

## Examples

Bad:

```cpp
// 1. Unrelated drive-by whitespace/line edits in a targeted fix:
-
 swMsg += pRuntime->ToWideStringReentrant(...);

// 2. Bundling a complex call-site rewrite into a CL adding StringToInt():
int StringToInt(WideStringView str) { ... }
std::optional<size_t> GuessSizeForVSWPrintf(...) {
  // Complex multi-pass buffer parser rewrite bundled into utility CL
}

// 3. Omitting notable refactoring steps, provenance, or secondary cleanups from description:
// Commit msg: "Refactor CPVT_Word caret calculations
//              Add CaretX() to simplify caret coordinate calculations."
// (Omits that CaretX() calls were also reduced by reusing results)
// Commit msg: "Add fxcrt::to_underlying to emulate C++23 utility"
// (Missing provenance note that implementation originates from Chromium)
```

Good:

```cpp
// 1. Keep untouched lines and whitespace intact in targeted fixes:
 swMsg += pRuntime->ToWideStringReentrant(...);

// 2. Add new utilities with simple call sites and defer complex refactorings:
int StringToInt(WideStringView str) { ... }
int GetIntValue() const { return StringToInt(data_); }

// 3. Document all refactorings, optimizations, provenance, and cleanups in description:
// "Refactor CPVT_Word caret calculations
//  Add CaretX() to simplify caret coordinate calculations. Reduce CaretX()
//  calls by reusing the results."
// "Add fxcrt::to_underlying to emulate C++23 utility.
//  The implementation majorly originates from Chromium pre-C++23 to_underlying()."
// "Additionally: cleaned up test fixture style and applied https://crrev.com/1485045."
```
