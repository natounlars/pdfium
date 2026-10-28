---
name: pdfium/remove-unused-methods-and-members
description: When creating or refactoring classes, remove unused methods, accessors, and members, avoid premature additions or dummy suppressors, and update stale lifetime comments
rubric: readability
severity: should_fix
---

**Rule.** When defining, modifying, or refactoring classes and structs, remove
unused member functions, constructors, boilerplate initializers, accessors
(getters/setters), and member variables rather than preserving unreferenced
code. Verify that retained fields and methods have active call sites or are
required by an external or base class contract. Do not introduce premature or
speculative fields, methods, or constructor parameters without active callers in
the CL; defer additions to changes where they are utilized. Additionally, when
refactoring renders a member variable unread or obsolete, delete the field and
its associated constructor parameters entirely instead of introducing dummy
accessors solely to silence unused-field compiler warnings. When removing or
renaming member variables, update or delete comments describing member
lifetimes, ownership, or destruction-order invariants so they accurately
reference the remaining active member names.

**Why.** Speculative or dead methods, unread member variables, and obsolete
constructors inflate class interfaces, increase memory footprint, and complicate
maintenance without reviewable call-site context. Adding dummy getters solely to
silence compiler warnings hides obsolete state and misleads readers about
required class invariants. Stale comments referencing deleted or renamed fields
obscure actual lifetime, ownership, and destruction-order invariants, leading to
maintenance errors.

## Examples

Bad:

```cpp
// Retaining dead accessors and unread fields during refactoring:
class BitMatrix {
 public:
  size_t GetWidth() const { return width_; }  // No callers.
 private:
  const size_t width_;  // Unread field.
};

// Adding dummy getters to silence warnings or leaving stale lifetime comments:
class FontStreamHandler {
 public:
  FXJSOBJTYPE GetObjType() const { return obj_type_; }  // Dummy getter.
 private:
  // `owned_font_stream_` must outlive `owned_stream_rec_`.
  RetainPtr<CFX_ReadOnlyVectorStream> owned_font_stream_;
  ScopedFXFTFaceRec const rec_;  // Renamed from owned_stream_rec_.
  RetainPtr<IFX_SeekableReadStream> owned_file_;  // Unused field left behind.
  const FXJSOBJTYPE obj_type_;  // Obsolete field.
};

// Introducing premature fields/methods ahead of time with no callers:
class CPVT_Word {
 public:
  bool is_rtl() const { return is_rtl_; }
 private:
  bool is_rtl_ = false;
};
```

Good:

```cpp
// Remove dead accessors and unread fields:
class BitMatrix {
  // width_ and GetWidth() removed; only actively used fields retained.
};

// Delete obsolete fields, dummy getters, and update stale lifetime comments:
class FontStreamHandler {
 private:
  // `owned_font_stream_` must outlive `rec_`.
  RetainPtr<CFX_ReadOnlyVectorStream> owned_font_stream_;
  ScopedFXFTFaceRec const rec_;
};

// Only introduce fields and methods in the CL where callers are added:
class CPVT_Word {
  // Members deferred to follow-up CL introducing call sites.
};
```
