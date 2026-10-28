---
name: pdfium/prefer-assignment-syntax-for-return-values
description: When initializing variables or smart pointers from expressions or function calls returning by value, use assignment syntax (`Type var = func()`) rather than direct constructor syntax (`Type var(func())`)
rubric: readability
severity: should_fix
---

**Rule.** When initializing a variable (such as a smart pointer RetainPtr<T>,
std::unique_ptr<T>, container, or value object) from a function call or
expression returning by value, use assignment syntax (`Type var = func()`)
rather than direct initialization (`Type var(func())`). Reserve direct
initialization with parentheses for invoking constructors with arguments or
explicit multi-parameter construction.

**Why.** Direct-initialization syntax (`Type var(expr)`) resembles invoking an
explicit constructor from raw arguments or pointers. Using copy-initialization
assignment syntax (`Type var = expr`) clearly communicates that the variable is
initialized from a returned value, avoids confusion with constructor dispatch,
and keeps variable initialization consistent across the codebase.

## Examples

Bad:

```cpp
// Direct initialization looks like calling an explicit constructor.
RetainPtr<const CPDF_Dictionary> pPageDict(
    m_pDocument->GetPageDictionary(iPage));
std::unique_ptr<CPDF_Object> pObj(parser->ParseIndirectObject(obj_num));
```

Good:

```cpp
// Assignment syntax clearly conveys initialization from a returned value.
RetainPtr<const CPDF_Dictionary> pPageDict =
    m_pDocument->GetPageDictionary(iPage);
std::unique_ptr<CPDF_Object> pObj =
    parser->ParseIndirectObject(obj_num);
```
