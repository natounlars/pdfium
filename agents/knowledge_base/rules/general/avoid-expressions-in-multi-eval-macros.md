---
name: pdfium/avoid-expressions-in-multi-eval-macros
description: When passing arguments to function-like macros that evaluate parameters multiple times, assign function calls or computed expressions to local variables first
rubric: safety
severity: should_fix
---

**Rule.** Do not pass function calls, method invocations (such as `.subspan()`),
operations with side effects, or computed expressions directly into arguments of
function-like macros (e.g., `FXSYS_UINT16_GET_MSBFIRST`, `FXSYS_IsFloatEqual`,
`JBIG2_PUTDWORD`) that evaluate their parameters multiple times. Evaluate the
expression once into a local variable before passing it to the macro, or replace
the macro with an inline function or `constexpr` helper.

**Why.** Function-like preprocessor macros expand arguments textually without
creating temporary variables. When a parameter appears multiple times in the
macro definition, any passed expression is re-evaluated on each occurrence. This
leads to redundant computation, performance penalties, and severe bugs if the
expression produces side effects or non-idempotent state changes.

## Examples

Bad:

```cpp
// Bad: Expressions and function calls are re-evaluated multiple times.
size_t index = FXSYS_UINT16_GET_MSBFIRST(gsub.subspan(4, 2));
if (FXSYS_IsFloatEqual(CalculateDelta(), 0.0f)) {
  return;
}
JBIG2_PUTDWORD(lineDst, DoComposeWithMask(op, tmp1, tmp2, maskM));
```

Good:

```cpp
// Good: Evaluate expressions into local variables before macro expansion.
auto scriptlist_span = gsub.subspan(4, 2);
size_t index = FXSYS_UINT16_GET_MSBFIRST(scriptlist_span);

float delta = CalculateDelta();
if (FXSYS_IsFloatEqual(delta, 0.0f)) {
  return;
}

uint32_t composed = DoComposeWithMask(op, tmp1, tmp2, maskM);
JBIG2_PUTDWORD(lineDst, composed);
```
