---
name: pdfium/consistent-member-access-across-operator-overloads
description: When defining sibling operator overloads for a class, maintain a consistent access style across the overload set by consistently using direct member variables or getter methods instead of mixing styles.
rubric: readability
severity: nit
---

**Rule.** When implementing sibling operator overloads (such as friend
operator== or comparison overloads) or member functions in a class, maintain a
consistent access style for internal state across the overload set. Consistently
access private member variables directly or consistently use getter methods,
rather than mixing direct member access and accessor calls across sibling
overloads.

**Why.** Mixing direct private field access and getter method calls across
sibling operator overloads within the same class definition creates unnecessary
stylistic inconsistency and can misleadingly imply differing semantics or
conversion invariants across overloads.

## Examples

Bad:

```cpp
friend inline bool operator==(const ObservedPtr& lhs, const ObservedPtr& rhs) {
  return lhs.observable_ == rhs.observable_;
}
template <typename U>
friend inline bool operator==(const ObservedPtr& lhs, const U* rhs) {
  return lhs.Get() == rhs;
}
```

Good:

```cpp
friend inline bool operator==(const ObservedPtr& lhs, const ObservedPtr& rhs) {
  return lhs.observable_ == rhs.observable_;
}
template <typename U>
friend inline bool operator==(const ObservedPtr& lhs, const U* rhs) {
  return lhs.observable_ == rhs;
}
```
