---
name: pdfium/name-default-enumerators-knone-without-prefixes
description: When defining default or absent options in an enum class, name the enumerator kNone rather than adding redundant modifier prefixes
rubric: readability
severity: nit
---

**Rule.** When defining an enumerator representing the default, absent, or no-op
state in an enum or enum class, name it `kNone` (or `kDefault` / `kInvalid`
where appropriate) rather than prefixing it with redundant modifier or action
prefixes (such as `kForceNone` or `kOptionNone`).

**Why.** In an enum defining modifiers, actions, or options, the absence of any
option signifies that no modifier is applied. Adding active modifier prefixes
like 'Force' to 'None' is redundant and unnatural because nothing is being
forced.

## Examples

Bad:

```cpp
enum class WSTRModifier {
  kForceNone,
  kForceAnsi,
  kForceUnicode,
  kForceInt64,
};
```

Good:

```cpp
enum class WSTRModifier {
  kNone,
  kForceAnsi,
  kForceUnicode,
  kForceInt64,
};
```
