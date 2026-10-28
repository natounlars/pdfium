---
name: pdfium/use-class-helper-methods-consistently
description: When implementing class member functions or assertions, use dedicated class helper methods and state predicates instead of directly inspecting underlying member fields
rubric: readability
severity: nit
---

**Rule.** When a class provides helper methods or state predicates (such as
`CharsRemain()`, `HasMoreTokens()`, or `IsValid()`), use those helpers
consistently across member methods and assertions rather than directly querying
underlying member fields. Avoid open-coding member field checks (such as
`!cur_.IsEmpty()`) when an established class helper already expresses the
abstraction.

**Why.** Using class helper methods and state predicates uniformly across member
functions and assertions encapsulates internal representation details, prevents
logic divergence if underlying fields change, and improves readability by
stating domain intent directly.

## Examples

Bad:

```cpp
CFX_CSSValueListParser::CFX_CSSValueListParser(WideStringView list,
                                               wchar_t separator)
    : cur_(list), separator_(separator) {
  DCHECK(!cur_.IsEmpty());
}
```

Good:

```cpp
CFX_CSSValueListParser::CFX_CSSValueListParser(WideStringView list,
                                               wchar_t separator)
    : cur_(list), separator_(separator) {
  DCHECK(CharsRemain());
}
```
