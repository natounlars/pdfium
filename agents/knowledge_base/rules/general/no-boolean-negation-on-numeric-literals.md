---
name: pdfium/no-boolean-negation-on-numeric-literals
description: When initializing or assigning integer variables and constants, use explicit integer literals instead of boolean negation on numbers like !0 or !1
rubric: readability
severity: should_fix
---

**Rule.** Do not initialize or assign integer variables, constants, or return
values using boolean negation on numeric literals (such as `!0` or `!1`). Use
explicit integer literals (such as `1` or `0`) for integer types, or boolean
literals (`true` or `false`) if the entity has boolean type.

**Why.** Using boolean negation on integer literals (such as `!0` to denote `1`)
is an obscure idiom in C++ that impairs readability and creates ambiguity about
whether an integer or boolean value is intended.

## Examples

Bad:

```cpp
constexpr int kPass = !0;
constexpr int kFail = !1;
```

Good:

```cpp
constexpr int kPass = 1;
constexpr int kFail = 0;
```
