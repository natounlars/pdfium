---
name: pdfium/prefer-public-const-queries-over-friend-test
description: When inspecting class state in unit tests, expose safe read-only query methods publicly rather than using FRIEND_TEST declarations
rubric: readability
severity: should_fix
---

**Rule.** Prefer making safe, non-mutating state inspection methods (const
member functions and predicates) public rather than keeping them protected or
private and granting access to unit tests via FRIEND_TEST declarations. Use
FRIEND_TEST only when testing truly private internal invariants that would be
unsafe or inappropriate to expose on the public interface.

**Why.** Exposing safe const queries on the public interface provides a clean,
reusable API for callers and tests alike without test-specific friendship
boilerplate. Using FRIEND_TEST unnecessarily couples production class headers to
specific test fixture names and creates artificial encapsulation barriers around
harmless read-only inspection methods.

## Examples

Bad:

```cpp
class CFX_DIBitmap {
 protected:
  FRIEND_TEST(CFXDIBitmapTest, UnPreMultiplyFromCleared);
  FRIEND_TEST(CFXDIBitmapTest, UnPreMultiplyFromPreMultiplied);

  bool IsPremultiplied() const;
};
```

Good:

```cpp
class CFX_DIBitmap {
 public:
  bool IsPremultiplied() const;
};
```
