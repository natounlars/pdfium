---
name: pdfium/omit-redundant-constructor-member-assertions
description: In class constructors, do not add redundant DCHECK or CHECK assertions verifying that default-initialized member fields are null, empty, or unassigned
rubric: readability
severity: nit
---

**Rule.** Do not add redundant DCHECK or CHECK assertions in class constructors
to verify that default-initialized or unassigned member variables are null,
empty, or false. Because constructors execute only once during instance creation
and cannot be re-entered on the same object, asserting initial member state
before first assignment is unnecessary.

**Why.** Constructors initialize freshly instantiated objects where member
variables already hold their declaration-default or default-constructed values.
Asserting that a member is null or unassigned prior to its first assignment adds
visual clutter and redundant debug checks without providing diagnostic value.

## Examples

Bad:

```cpp
CFX_SkiaDeviceDriver::CFX_SkiaDeviceDriver(...) {
  // Redundant check on default-initialized member in constructor.
  DCHECK(!m_pOriginalBitmap);
  m_pOriginalBitmap = std::move(m_pBitmap);
}
```

Good:

```cpp
CFX_SkiaDeviceDriver::CFX_SkiaDeviceDriver(...) {
  m_pOriginalBitmap = std::move(m_pBitmap);
}
```
