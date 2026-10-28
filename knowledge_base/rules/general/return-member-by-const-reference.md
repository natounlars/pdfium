---
name: pdfium/return-member-by-const-reference
description: When defining getter methods or member accessors that return existing member variables, return by const reference (const T&) rather than by value to avoid redundant copies
rubric: safety
severity: should_fix
---

**Rule.** When defining member accessor or getter functions that return existing
class member fields, structs, or non-primitive objects (such as `CFX_Size`,
`CFX_Matrix`, `CFX_FloatRect`, `ByteString`, or containers), return them by
`const` reference (`const T&`) instead of by value. Reserve by-value return
types for primitive/scalar types, synthetic/computed values created on the
stack, or functions transferring ownership.

**Why.** Returning member variables by value creates a full copy of the member
object on every invocation, causing unnecessary heap allocations and CPU copy
overhead. Returning by `const` reference avoids copying while preserving
encapsulation and const correctness.

## Examples

Bad:

```cpp
class CPDF_ImageObject {
 public:
  CFX_Size GetMaskSize() const { return mask_size_; }
  CFX_Matrix matrix() const { return matrix_; }

 private:
  CFX_Size mask_size_;
  CFX_Matrix matrix_;
};
```

Good:

```cpp
class CPDF_ImageObject {
 public:
  const CFX_Size& GetMaskSize() const { return mask_size_; }
  const CFX_Matrix& matrix() const { return matrix_; }

 private:
  CFX_Size mask_size_;
  CFX_Matrix matrix_;
};
```
