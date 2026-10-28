---
name: pdfium/separate-optional-presence-from-flag-checks
description: When unwrapping std::optional values, separate general presence checks from specific flag conditions so general value assignments are not inadvertently bypassed
rubric: correctness
severity: should_fix
---

**Rule.** When extracting values from an optional container (such as
std::optional<T>), do not combine the presence check (has_value()) with specific
flag or sub-property tests in a single compound condition if general fields must
be extracted whenever present. Guard general value extraction with an outer
presence check and nest specific flag or attribute checks in separate inner
conditionals.

**Why.** Combining an optional presence check with a specific flag or property
test in a single compound condition causes any general field assignments placed
inside that block to be skipped when the optional is present but the specific
flag is not set, leaving variables with unintended default values.

## Examples

Bad:

```cpp
if (code_page_range.has_value() && (code_page_range.value()[0] & (1 << 31))) {
  style |= pdfium::kFontStyleSymbolic;
  os2_codepage_mask = code_page_range.value()[0];
}
```

Good:

```cpp
if (code_page_range.has_value()) {
  if (code_page_range.value()[0] & (1 << 31)) {
    style |= pdfium::kFontStyleSymbolic;
  }
  os2_codepage_mask = code_page_range.value()[0];
}
```
