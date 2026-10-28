---
name: pdfium/drop-redundant-variant-qualifiers
description: When removing paired or alternative variants so only one implementation remains, drop redundant distinguishing qualifiers (e.g., Forward, Sync) to simplify names
rubric: readability
severity: nit
---

**Rule.** When removing an inverse or alternative variant (such as a reverse
counterpart) so that only a single implementation remains, drop redundant
distinguishing qualifiers (such as Forward, Direct, or Sync) from class, struct,
function, and file names. Simplify the remaining identifier to the canonical
base name to avoid unnecessary verbosity and keep class names aligned with
enclosing header and file names.

**Why.** Disambiguating qualifiers are only needed when multiple variants
coexist. Once alternative variants are removed, retaining distinguishing
prefixes or suffixes adds verbosity, confuses readers about whether other
implementations still exist, and causes discrepancies between class and file
names.

## Examples

Bad:

```cpp
// After removing CPDFSDK_AnnotReverseIteration:
class CPDFSDK_AnnotForwardIteration {
 public:
  explicit CPDFSDK_AnnotForwardIteration(CPDFSDK_PageView* page_view);
  ...
};
```

Good:

```cpp
class CPDFSDK_AnnotIteration {
 public:
  explicit CPDFSDK_AnnotIteration(CPDFSDK_PageView* page_view);
  ...
};
```
