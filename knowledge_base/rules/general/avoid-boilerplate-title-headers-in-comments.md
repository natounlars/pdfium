---
name: pdfium/avoid-boilerplate-title-headers-in-comments
description: When writing code comments, avoid boilerplate title headers, section labels, or all-caps banner headings; state explanations, invariants, and expectations directly in narrative prose.
rubric: readability
severity: nit
---

**Rule.** Do not add formulaic title headers, section labels, or shouty all-caps
banner headings (such as `// Expectation:`, `// Overview:`, `// Description:`,
or `// MATHEMATICAL PROOF FOR SAFE ADDITION:`) to code comments. State
explanations, test expectations, safety proofs, and invariants directly and
concisely in standard narrative prose without introductory label lines.

**Why.** Formulaic headers, section labels, and all-caps banner titles add
visual noise and boilerplate clutter without conveying technical value. Writing
explanations, invariants, and expectations directly in natural prose keeps
comments clean, readable, and focused on technical substance.

## Examples

Bad:

```cpp
// Expectation (Correct Unicode Bidirectional Algorithm Layout):
// With SetAutoReturn(true) and a constrained plate width, the text wraps
// across lines according to character directions.

// MATHEMATICAL PROOF FOR SAFE ADDITION:
// `ubidi_getVisualRun()` guarantees `run_start` is strictly bounded by
// `line_length`. Proved `line_start + line_length` doesn't overflow
// above with `safe_line_end`. Therefore, `run_start + line_start`
// cannot overflow.
```

Good:

```cpp
// With SetAutoReturn(true) and a constrained plate width, the text wraps
// across lines according to character directions.

// `ubidi_getVisualRun()` guarantees `run_start` is strictly bounded by
// `line_length`. Proved `line_start + line_length` doesn't overflow
// above with `safe_line_end`. Therefore, `run_start + line_start`
// cannot overflow.
```
