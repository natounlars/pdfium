---
name: pdfium/update-accessor-types-when-modifying-member-types
description: When changing or narrowing the type of a member variable, update corresponding getter and setter accessor methods to return or accept the matching type
rubric: correctness
severity: should_fix
---

**Rule.** When narrowing, widening, or modifying the type of a class member
variable, update all corresponding getter and setter accessor methods to return
or accept the updated type. Do not leave accessors using outdated or wider types
that cause unintended implicit conversions.

**Why.** Leaving accessors with mismatched types introduces unnecessary implicit
type conversions or truncations, obscures the true representation of internal
state, and can lead to signedness or overflow bugs at call sites.

## Examples

Bad:

```cpp
class JBig2ArithCtx {
 public:
  // BAD: Getter returns wider type 'unsigned int' while member is 'uint8_t'.
  unsigned int I() const { return i_; }
  void SetI(unsigned int i) { i_ = i; }

 private:
  uint8_t i_ = 0;
};
```

Good:

```cpp
class JBig2ArithCtx {
 public:
  // GOOD: Getter and setter types match the updated 'uint8_t' member.
  uint8_t I() const { return i_; }
  void SetI(uint8_t i) { i_ = i; }

 private:
  uint8_t i_ = 0;
};
```
