---
name: pdfium/consistent-peer-accessor-naming
description: When defining or updating class accessors and property methods, maintain naming consistency with peer methods by uniformly including or omitting Get prefixes.
rubric: readability
severity: nit
---

**Rule.** Maintain consistent naming conventions across peer accessors, getters,
and property methods in the same class. If existing peer accessors omit the Get
prefix (such as AscentY() and DescentY()), do not add new sibling accessors with
a Get prefix (such as GetCaretX()); conversely, if the class systematically uses
Get-prefixed getters, follow that pattern consistently.

**Why.** Inconsistent accessor naming within a class—such as mixing Get-prefixed
getters with unprefixed property accessors—creates an unpredictable class
interface and degrades code readability.

## Examples

Bad:

```cpp
class CPVT_Word {
 public:
  float AscentY() const { return location_.y + ascent_; }
  float DescentY() const { return location_.y + descent_; }
  float GetCaretX() const { return location_.x + width_; }
};
```

Good:

```cpp
class CPVT_Word {
 public:
  float AscentY() const { return location_.y + ascent_; }
  float DescentY() const { return location_.y + descent_; }
  float CaretX() const { return location_.x + width_; }
};
```
