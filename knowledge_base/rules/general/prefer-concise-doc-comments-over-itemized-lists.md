---
name: pdfium/prefer-concise-doc-comments-over-itemized-lists
description: When writing function doc comments describing simple preconditions or validation criteria, prefer a single concise sentence over an itemized or numbered list
rubric: readability
severity: nit
---

**Rule.** When documenting function contracts, preconditions, or validation
criteria in doc comments (`// ...`), summarize simple requirements in a single
clear, concise sentence. Avoid formatting simple multi-part checks as itemized
or numbered lists when a brief sentence expresses the invariant without visual
clutter.

**Why.** Itemized and numbered lists for simple preconditions or validation
checks add vertical line bloat and visual noise to declarations without adding
clarity. A single well-structured sentence keeps declarations clean, concise,
and easy to read at call sites.

## Examples

Bad:

```cpp
// Ensures `page_dict` satisfies all of these conditions:
// 1. Is non-null.
// 2. Has a /Type key.
// 3. The /Type value is a name and the name is /Page.
static bool IsValidPageDict(const CPDF_Dictionary* page_dict);
```

Good:

```cpp
// Ensures `page_dict` is non-null and has a /Type key with name value /Page.
static bool IsValidPageDict(const CPDF_Dictionary* page_dict);
```
