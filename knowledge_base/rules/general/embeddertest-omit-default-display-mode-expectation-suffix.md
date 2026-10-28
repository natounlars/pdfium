---
name: pdfium/embeddertest-omit-default-display-mode-expectation-suffix
description: In embedder test expectation names and golden image filenames, omit suffixes for default display modes and qualify only non-default rendering modes
rubric: readability
severity: nit
---

**Rule.** In embedder test expectation names and golden image filenames, do not
append suffixes for default display modes (such as `_normal_display` or
`_display`); only qualify non-default modes (such as `_print`).

**Why.** Standard on-screen display is the implicit default mode across PDFium
rendering fixtures. Explicitly qualifying default display modes in expectation
names adds redundant verbosity, whereas reserving suffixes for non-default modes
(such as print rendering) clearly distinguishes test variations.

## Examples

Bad:

```cpp
// Redundant suffix for standard/default display mode.
VerifySavedDocumentWithExpectationSuffix(
    "flatten_noview_annot_normal_display");
```

Good:

```cpp
// Default display mode uses the base expectation name without suffix.
VerifySavedDocumentWithExpectationSuffix("flatten_noview_annot");

// Non-default modes explicitly qualify the mode.
VerifySavedDocumentWithExpectationSuffix("flatten_noview_annot_print");
```
