---
name: pdfium/avoid-intermediate-strings-for-numeric-constants
description: When handling known integer constants across branches, assign numeric values directly instead of storing numeric string literals in intermediate string objects to parse later
rubric: readability
severity: should_fix
---

**Rule.** Do not construct intermediate string objects holding constant numeric
literals merely to parse them back into integers later. Assign and manipulate
integer variables directly, and reserve string parsing (such as `GetInteger()`
or `base::StringToInt()`) only for dynamic substring inputs.

**Why.** Constructing and reassigning string objects with numeric literals (like
"0" or "1") only to call a parsing method introduces unnecessary string
allocations, copies, and conversion overhead while obscuring simple integer
logic.

## Examples

Bad:

```cpp
WideString wsIndex = L"0";
if (bAll) {
  wsIndex = L"1";
} else {
  wsIndex = wsCondition.Substr(i, szLen - 1 - i);
}
int32_t count = wsIndex.GetInteger();
```

Good:

```cpp
int32_t count = 0;
if (bAll) {
  count = 1;
} else {
  count = wsCondition.Substr(i, szLen - 1 - i).GetInteger();
}
```
