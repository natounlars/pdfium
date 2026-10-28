---
name: pdfium/prefer-equal-to-over-equal-than
description: When naming comparison operations, predicates, or enum values alongside GreaterThan and LessThan, use EqualTo rather than EqualThan
rubric: readability
severity: nit
---

**Rule.** When naming comparison operations, predicates, variables, or enum
values alongside `GreaterThan` and `LessThan`, use `EqualTo` (or `equal_to`)
rather than `EqualThan` (or `equal_than`).

**Why.** In English grammar, 'greater' and 'less' are comparative adjectives
taking 'than', whereas 'equal' takes the preposition 'to'. Using 'EqualThan' is
ungrammatical and typically arises as a copy-paste artifact from adjacent
GreaterThan/LessThan enumerators.

## Examples

Bad:

```cpp
enum class ComposeToOp {
  kDestNotAlignedSrcGreaterThanDest,
  kDestNotAlignedSrcEqualThanDest,
  kDestNotAlignedSrcLessThanDest,
};
```

Good:

```cpp
enum class ComposeToOp {
  kDestNotAlignedSrcGreaterThanDest,
  kDestNotAlignedSrcEqualToDest,
  kDestNotAlignedSrcLessThanDest,
};
```
