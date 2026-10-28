---
name: pdfium/prefer-ternary-for-mutually-exclusive-conditions
description: 'When selecting between mutually exclusive boolean alternatives formatted as (cond && A) || (!cond && B), prefer the ternary conditional operator cond ? A : B'
rubric: readability
severity: nit
---

**Rule.** Prefer the ternary conditional operator (`cond ? expr1 : expr2` or
`cond ? A : B`) over mutually exclusive compound boolean expressions of the form
`(cond && expr1) || (!cond && expr2)`. When selecting between two expressions
based on the presence versus absence of a condition in return statements,
variable assignments, or branch guards, use a ternary expression (or cache the
condition in a local variable) rather than duplicating condition checks across
positive and negated terms.

**Why.** Compound boolean expressions of the form `(cond && A) || (!cond && B)`
repeat condition checks, potentially evaluating `cond` twice or re-executing
functions when the first term is false. Using the ternary conditional operator
makes the if-else relationship explicit, evaluates the condition exactly once,
simplifies boolean logic, and improves readability.

## Examples

Bad:

```cpp
// Bad: Redundant condition checks in return statement
bool IsNormalCharacter(const CPDF_TextPage::CharInfo& char_info) {
  return (char_info.unicode() != 0 && !IsControlChar(char_info)) ||
         (char_info.unicode() == 0 && char_info.char_code() != 0);
}

// Bad: Evaluates backdrop->IsAlphaFormat() twice across OR terms
if ((backdrop->IsAlphaFormat() && device_->RenderCapAlphaOutput()) ||
    (!backdrop->IsAlphaFormat() && device_->RenderCapGetBits())) {
  device_->GetDIBits(backdrop, bbox.left, bbox.top);
  return backdrop;
}
```

Good:

```cpp
// Good: Direct ternary in return statement
bool IsNormalCharacter(const CPDF_TextPage::CharInfo& char_info) {
  return char_info.unicode() != 0 ? !IsControlChar(char_info)
                                  : char_info.char_code() != 0;
}

// Good: Evaluates condition once using ternary selection
const bool cap_to_check = backdrop->IsAlphaFormat()
                              ? device_->RenderCapAlphaOutput()
                              : device_->RenderCapGetBits();
if (cap_to_check) {
  device_->GetDIBits(backdrop, bbox.left, bbox.top);
  return backdrop;
}
```
