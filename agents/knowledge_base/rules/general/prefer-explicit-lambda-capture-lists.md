---
name: pdfium/prefer-explicit-lambda-capture-lists
description: When writing lambda expressions, explicitly list captured variables instead of default captures and capture specific values rather than this when sufficient
rubric: readability
severity: should_fix
---

**Rule.** Explicitly list all captured variables in lambda capture clauses
rather than using default captures (`[&]` or `[=]`). Additionally, when a lambda
defined inside a member function only needs specific member variables or getter
results from the enclosing object, capture only those individual values (or use
lambda init-captures) rather than capturing `this`.

**Why.** Default capture modes (`[&]` and `[=]`) obscure data dependencies and
object lifetimes, risk dangling references, and make refactoring error-prone.
Capturing `this` when only specific member values are needed unnecessarily
couples the lambda to the entire enclosing object's lifetime and state;
capturing only required values makes dependencies explicit and keeps the lambda
self-contained.

## Examples

Bad:

```cpp
// Bad: Default capture obscures captured state and dependencies.
auto get_alignment_offset = [&](float line_width) {
  switch (vt_->GetAlignment()) {
    case CPVT_VariableText::Alignment::kLeft:
      return 0.0f;
    case CPVT_VariableText::Alignment::kCenter:
      return (typeset_width - line_width) * 0.5f;
    case CPVT_VariableText::Alignment::kRight:
      return typeset_width - line_width;
  }
};

// Bad: Unnecessarily capturing `this` when only a getter result is needed.
auto get_alignment_offset = [this, typeset_width](float line_width) {
  switch (vt_->GetAlignment()) {
    case CPVT_VariableText::Alignment::kLeft:
      return 0.0f;
    case CPVT_VariableText::Alignment::kCenter:
      return (typeset_width - line_width) * 0.5f;
    case CPVT_VariableText::Alignment::kRight:
      return typeset_width - line_width;
  }
};
```

Good:

```cpp
// Good: Explicit capture list capturing only the required values.
CPVT_VariableText::Alignment alignment = vt_->GetAlignment();
auto get_alignment_offset = [alignment, typeset_width](float line_width) {
  switch (alignment) {
    case CPVT_VariableText::Alignment::kLeft:
      return 0.0f;
    case CPVT_VariableText::Alignment::kCenter:
      return (typeset_width - line_width) * 0.5f;
    case CPVT_VariableText::Alignment::kRight:
      return typeset_width - line_width;
  }
};
```
