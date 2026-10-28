---
name: pdfium/declare-preferred-wrappers-before-low-level-accessors
description: In class header declarations, place preferred high-level wrapper methods above low-level or raw accessors so readers encounter the safer API first.
rubric: readability
severity: nit
---

**Rule.** In class header declarations that provide both high-level convenience
or wrapper methods and low-level raw accessors (or internal interface getters),
declare the preferred wrapper methods before the low-level accessors. Placing
preferred wrapper methods earlier guides callers and readers to the safer,
higher-level interface first.

**Why.** Placing higher-level wrapper methods ahead of raw, internal, or
low-level accessors makes class headers self-documenting and ensures consumers
encounter the preferred, safer API first rather than reaching for internal
interfaces.

## Examples

Bad:

```cpp
// Low-level raw accessor
PageDataIface* GetPageData() const;

// Preferred wrapper
RetainPtr<CPDF_StreamAcc> GetFontFileStreamAcc(
    RetainPtr<const CPDF_Stream> stream);
```

Good:

```cpp
// Preferred wrapper
RetainPtr<CPDF_StreamAcc> GetFontFileStreamAcc(
    RetainPtr<const CPDF_Stream> stream);

// Low-level raw accessor
PageDataIface* GetPageData() const;
```
