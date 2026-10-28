---
name: pdfium/avoid-constructor-parameters-for-invariant-constants
description: When initializing class members, avoid constructor parameters for invariant constants; define class-scoped static constexpr members and use in-class initializers or default constructors.
rubric: design
severity: should_fix
---

**Rule.** Do not add constructor parameters for values or configuration limits
that are always passed as invariant constants across callers. Instead, define
the constant as a class-scoped static constexpr member and initialize the member
variable directly in its declaration or rely on a default constructor.

**Why.** Parameterizing constructors with invariant constants adds unnecessary
parameter boilerplate across call sites, couples callers to internal sizing
limits, and obscures class invariants that could otherwise be verified with
class-scoped static_asserts.

## Examples

Bad:

```cpp
// In header:
class UndoStack {
 public:
  explicit UndoStack(size_t max_undo_items);

 private:
  size_t max_undo_items_;
};

// In .cpp:
const int kEditUndoMaxItems = 10000;
CPWL_EditImpl::CPWL_EditImpl() : undo_(kEditUndoMaxItems) {}
```

Good:

```cpp
// In header:
class UndoStack {
 public:
  UndoStack();

 private:
  static constexpr int kEditUndoMaxItems = 10000;
  static constexpr int kMinEditUndoMaxItems = 4;
  static_assert(kEditUndoMaxItems >= kMinEditUndoMaxItems, "...");

  size_t max_undo_items_ = kEditUndoMaxItems;
};
```
