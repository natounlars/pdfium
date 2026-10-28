---
name: pdfium/order-data-members-to-minimize-padding
description: Order struct and class data members—grouping pointers and smart pointers before scalars and packing small types together—to minimize alignment padding
rubric: safety
severity: nit
---

**Rule.** In class and struct declarations, order data members to minimize
structure padding and eliminate internal alignment holes. Group pointer and
smart-pointer members (such as raw pointers, `std::unique_ptr`, `RetainPtr`, or
`UnownedPtr`) before scalar and primitive members, and group small fields (such
as `bool`, 8-bit/16-bit integers, or small enums) together rather than
interleaving them between larger aligned types. Take platform-dependent type
sizes (such as 2-byte `wchar_t` on Windows vs. 4-byte on POSIX) into account
when packing fields into 4-byte or 8-byte boundaries.

**Why.** Compilers align struct and class data members to multiples of their
natural alignment size by inserting padding bytes between fields. Interleaving
pointers, large structs, or scalars with 1-byte booleans or 2-byte types causes
padding bytes after each small member, unnecessarily inflating object size and
cache footprint. Ordering members by decreasing alignment and size keeps
declarations cleanly organized and minimizes layout bloat across platforms.

## Examples

Bad:

```cpp
// Bad: Interleaving pointers, scalars, and small types creates padding holes.
class CPDF_IccProfile {
 private:
  RetainPtr<const CPDF_StreamAcc> const stream_acc_;
  const bool is_srgb_ = false;  // 1 byte (+ 3 bytes padding)
  uint32_t src_components_ = 0;  // 4 bytes
  std::unique_ptr<fxcodec::IccTransform> transform_;  // 8 bytes (align 8)
  bool is_calibrated_ = false;  // 1 byte (+ 7 bytes padding at end)
};

struct CharInfo {
  CharType char_type_ = CharType::kNormal;  // 1 byte (+ 3 bytes padding)
  uint32_t char_code_ = 0;                  // 4 bytes
  wchar_t unicode_ = 0;                     // 2 bytes on Windows (+ 2 bytes padding)
  CFX_PointF origin_;                       // 8 bytes (align 4/8)
};
```

Good:

```cpp
// Good: Group pointers first, then scalars, and pack small types together.
class CPDF_IccProfile {
 private:
  RetainPtr<const CPDF_StreamAcc> const stream_acc_;
  std::unique_ptr<fxcodec::IccTransform> transform_;
  uint32_t src_components_ = 0;
  const bool is_srgb_ = false;
  bool is_calibrated_ = false;  // Packs with is_srgb_ without extra padding
};

struct CharInfo {
  CharType char_type_ = CharType::kNormal;  // 1 byte
  wchar_t unicode_ = 0;  // 2 bytes on Windows (packs with char_type_ into 4 bytes)
  uint32_t char_code_ = 0;                  // 4 bytes
  CFX_PointF origin_;                       // 8 bytes (align 4/8)
};
```
