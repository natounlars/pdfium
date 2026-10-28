---
name: pdfium/avoid-gratuitous-variable-renaming-churn
description: When hoisting, restructuring, or refactoring existing code, avoid gratuitously renaming local variables or identifiers unless needed to resolve collisions or ambiguity
rubric: readability
severity: nit
---

**Rule.** Do not rename existing local variables, parameters, or identifiers
during code refactoring or hoisting unless renaming is required to resolve a
scope collision or fix genuine ambiguity. Preserve established, concise variable
names to minimize diff churn and review noise.

**Why.** Gratuitously renaming variables during refactoring produces extensive
diff churn across unchanged logic, obscures the primary functional changes, and
adds cognitive overhead for code reviewers and future git history inspections.

## Examples

Bad:

```cpp
CPVT_Word peek_word;
bool has_word = vt_iterator->GetWord(peek_word);

bool use_continuous_formatting_for_word = use_continuous_formatting;
if (use_continuous_formatting_for_word && has_word && peek_word.is_rtl()) {
  use_continuous_formatting_for_word = false;
}
new_point = CFX_PointF(peek_word.location().x + offset.x,
                       peek_word.location().y + offset.y);
```

Good:

```cpp
CPVT_Word word;
bool has_word = vt_iterator->GetWord(word);

bool use_continuous_formatting_for_word = use_continuous_formatting;
if (use_continuous_formatting_for_word && has_word && word.is_rtl()) {
  use_continuous_formatting_for_word = false;
}
new_point = CFX_PointF(word.location().x + offset.x,
                       word.location().y + offset.y);
```
