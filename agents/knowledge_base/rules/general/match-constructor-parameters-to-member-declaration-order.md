---
name: pdfium/match-constructor-parameters-to-member-declaration-order
description: When declaring or implementing class constructors, order constructor parameters to match the declaration order of the corresponding class member variables
rubric: readability
severity: should_fix
---

**Rule.** Order constructor parameters to match the declaration and
initialization order of their corresponding class member variables. Keep
constructor signatures and member initializer lists aligned with the sequence in
which data members are declared in the class header.

**Why.** Aligning constructor parameters with member variable declaration order
ensures consistency between signatures, member initializers, and field
declarations, reducing cognitive load and avoiding confusion about member
initialization order.

## Examples

Bad:

```cpp
class CFX_Face {
 public:
  // Bad: constructor parameters are out of order relative to member variables.
  CFX_Face(FT_FaceRec* rec,
           RetainPtr<Retainable> desc,
           RetainPtr<CFX_ReadOnlySpanStream> font_stream);

 private:
  RetainPtr<Retainable> desc_;
  RetainPtr<CFX_ReadOnlySpanStream> font_stream_;
  ScopedFXFTFaceRec const rec_;
};
```

Good:

```cpp
class CFX_Face {
 public:
  // Good: constructor parameters match member variable declaration order.
  CFX_Face(RetainPtr<Retainable> desc,
           RetainPtr<CFX_ReadOnlySpanStream> font_stream,
           FT_FaceRec* rec);

 private:
  RetainPtr<Retainable> desc_;
  RetainPtr<CFX_ReadOnlySpanStream> font_stream_;
  ScopedFXFTFaceRec const rec_;
};
```
