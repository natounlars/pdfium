---
name: pdfium/require-safety-comment-on-unsafe-buffers
description: 'Prefer pdfium::span; use UNSAFE_TODO for unaudited code, require concrete // SAFETY: comments on UNSAFE_BUFFERS, minimize wrapper scopes, and annotate caller contracts with UNSAFE_BUFFER_USAGE'
rubric: safety
severity: should_fix
---

**Rule.** Prefer refactoring APIs and call sites to use `pdfium::span` to
eliminate unsafe buffer manipulation. When pointer arithmetic or raw buffer
access is unavoidable:

1. **Audited vs. Unaudited**: Use `UNSAFE_TODO(...)` for legacy, uninvestigated, or unaudited code pending span refactoring. Reserve `UNSAFE_BUFFERS(...)` for audited operations verified to be memory-safe, preserving existing safety comments during refactoring.
2. **SAFETY Comments**: Accompany every `UNSAFE_BUFFERS(...)` and `UNSAFE_BUFFER_USAGE` declaration/block with an immediately preceding `// SAFETY:` comment detailing concrete structural invariants, buffer capacities, loop invariants, or caller bounds contracts. Avoid vague placeholders (e.g., `// SAFETY: required from caller.`) and tautological restatements (e.g., `// SAFETY: i < len.`). When relying on a preceding assertion or guard, use standard phrasing such as `// SAFETY: CHECK() above.` or `// SAFETY: <condition> above.` rather than ad-hoc phrasing (e.g., `previous CHECK()`). For hot loops retaining raw pointer indexing to avoid span overhead, document both performance and bounds safety.
3. **Scoping and Formatting**: Minimize block scope to only the exact statements performing unsafe operations (do not enclose safe outer loops or safe integer math). For isolated expressions, place the `// SAFETY:` comment directly before the expression; for tightly interrelated multi-step pointer loops that cannot use spans, consolidate the sequence into a single `UNSAFE_BUFFERS({...})` block with an overarching rationale instead of scattering line-by-line annotations. For single statements or expressions, omit redundant enclosing curly braces `{ ... }`.
4. **Caller Contracts and Invocations**: Annotate function and constructor declarations in headers with `UNSAFE_BUFFER_USAGE` (and document caller requirements via `// SAFETY:`) when safety depends on caller-provided bounds. When calling `UNSAFE_BUFFER_USAGE` functions or constructors, wrap the entire invocation expression in `UNSAFE_BUFFERS(...)` (e.g., `UNSAFE_BUFFERS(WCString(format))`), rather than wrapping only argument sub-expressions, to properly suppress compiler diagnostics at the call site.

**Why.** `UNSAFE_BUFFERS(...)` and `UNSAFE_BUFFER_USAGE` disable compiler
`-Wunsafe-buffer-usage` diagnostics and opt out of compiler bounds safety
checks. Migrating to `pdfium::span` eliminates memory vulnerabilities at compile
time. Explicit, concrete `// SAFETY:` comments with standardized phrasing ensure
bounds contracts and preceding checks are verifiable and searchable during
review and maintenance. Minimizing wrapper scopes and omitting redundant braces
avoids suppressing compiler diagnostics on safe surrounding code. Annotating
header declarations with `UNSAFE_BUFFER_USAGE` forces callers to audit call
sites, where wrapping the full invocation expression correctly suppresses the
call-site diagnostic. Distinguishing unaudited code with `UNSAFE_TODO(...)`
tracks technical debt for future span refactoring.

## Examples

Bad:

```cpp
// Bad: Unaudited code in UNSAFE_BUFFERS without safety justification.
UNSAFE_BUFFERS({
  dest_scan += col_start * Bpp;
  backdrop_scan += col_start * Bpp;
});

// Bad: Non-standard phrasing, tautological comment, or redundant braces on single statement.
CHECK(IsValidIndex(index));
// SAFETY: previous CHECK().
return UNSAFE_BUFFERS({ m_pData->m_String[index] });

// Bad: Unannotated header declaration or vague placeholder comment.
void CopyContents(pdfium::span<const CharType> str);

// Bad: Wrapping argument rather than the UNSAFE_BUFFER_USAGE invocation itself.
auto guess = GuessSizeForVSWPrintf(WCString(UNSAFE_BUFFERS(format)), args);
```

Good:

```cpp
// Good: Use UNSAFE_TODO for unaudited code pending span refactoring.
UNSAFE_TODO({
  dest_scan += col_start * Bpp;
  backdrop_scan += col_start * Bpp;
});

// Good: Standardized SAFETY comment referencing check, minimized scope without braces.
CHECK(IsValidIndex(index));
// SAFETY: CHECK() above.
return UNSAFE_BUFFERS(m_pData->m_String[index]);

// Good: Header declaration annotated with UNSAFE_BUFFER_USAGE and concrete preconditions.
// SAFETY: Caller guarantees `m_String` capacity is at least `str.size() + 1`.
UNSAFE_BUFFER_USAGE void CopyContents(pdfium::span<const CharType> str);

// Good: Wrapping entire UNSAFE_BUFFER_USAGE constructor call.
auto guess = GuessSizeForVSWPrintf(UNSAFE_BUFFERS(WCString(format)), args);
```
