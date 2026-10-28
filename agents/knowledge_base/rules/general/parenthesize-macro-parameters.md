---
name: pdfium/parenthesize-macro-parameters
description: When defining function-like preprocessor macros, wrap macro parameters and expression replacements in parentheses to prevent operator precedence issues
rubric: readability
severity: nit
---

**Rule.** When defining function-like preprocessor macros, wrap every macro
parameter referenced in expressions in parentheses (e.g., `(param)`). Wrap
entire macro replacement expressions in parentheses where appropriate to ensure
correct operator precedence when arguments containing operators or member
accesses are passed.

**Why.** Macros perform textual substitution without respecting expression
boundaries. Omitting parentheses around parameters or macro bodies allows
operator precedence to bind unexpectedly when arguments with lower precedence or
member accesses are passed.

## Examples

Bad:

```cpp
#define CALL_FUNC(receiver, func_name) \
  reinterpret_cast<FuncType_##func_name>( \
      receiver.functions()[FuncId_##func_name])
```

Good:

```cpp
#define CALL_FUNC(receiver, func_name) \
  reinterpret_cast<FuncType_##func_name>( \
      (receiver).functions()[FuncId_##func_name])
```
