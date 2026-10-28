---
name: pdfium/document-conditional-behavior-accurately
description: When documenting classes, RAII scopers, functions, or code blocks whose actions are conditional, qualify comments with conditions or no-op behavior instead of unconditional statements
rubric: readability
severity: nit
---

**Rule.** When writing doc comments or implementation comments for classes, RAII
scopers, helper functions, methods, or code blocks whose side effects or
lifecycle steps depend on flags, runtime state, or constructor arguments,
accurately describe the conditional or no-op behavior rather than stating that
operations execute unconditionally. Qualify comments preceding conditional logic
with conditions (e.g., 'if needed') and explicitly state when an operation or
RAII cleanup step is conditionally executed or a no-op.

**Why.** Unconditionally describing actions of a conditional RAII helper,
utility function, or code block misleads readers into assuming side effects and
transformations always occur, obscuring skipped execution paths and leading to
faulty caller assumptions about object lifecycles.

## Examples

Bad:

```cpp
// Example 1: Unqualified comment on conditional RAII scoper
// Scoper that pre-multiplies a bitmap in the ctor and un-premultiplies in the dtor.
class ScopedPremultiplier {
 public:
  explicit ScopedPremultiplier(RetainPtr<CFX_DIBitmap> bitmap);
  ~ScopedPremultiplier();
};

// Example 2: Unqualified comment preceding conditional block
// Draw the stroke
if (stroke_alpha && !stroke_already_drawn) {
  DrawStroke();
}
```

Good:

```cpp
// Example 1: Accurately stating conditional or no-op behavior
// Scoper that pre-multiplies a bitmap in the ctor and un-premultiplies in the
// dtor if pre-multiplication was required; otherwise a no-op.
class ScopedPremultiplier {
 public:
  explicit ScopedPremultiplier(RetainPtr<CFX_DIBitmap> bitmap);
  ~ScopedPremultiplier();
};

// Example 2: Qualified comment reflecting conditional execution
// Draw the stroke if needed
if (stroke_alpha && !stroke_already_drawn) {
  DrawStroke();
}
```
