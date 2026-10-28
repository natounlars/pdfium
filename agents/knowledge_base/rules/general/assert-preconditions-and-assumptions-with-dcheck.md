---
name: pdfium/assert-preconditions-and-assumptions-with-dcheck
description: Assert caller preconditions, buffer sizes, bounded value ranges, enum subsets, and member invariants with (D)CHECK instead of defensive runtime branching, clamping, or comments
rubric: correctness
severity: blocking
---

**Rule.** When code relies on caller contracts, valid coordinates or indices,
expected buffer or span sizes, image dimensions, bit depths, enum variant
subsets (such as `FXDIB_Format`), bounded value ranges (such as channel integers
in [0, 255]), member invariants, lifecycle state (`Init()` / `Term()`),
container extraction results (`std::map::extract()`), or child structures and
dictionary entries guaranteed by prior validation, verify invariants explicitly
using `CHECK()` or `DCHECK()` (including relational assertion macros like
`CHECK_EQ()`, `DCHECK_EQ()`, `CHECK_GE()`, `DCHECK_GE()`, `CHECK_LE()`,
`DCHECK_LE()`, `CHECK_LT()`, and `CHECK_NE()`). Do not leave preconditions
unverified, rely solely on comments stating caller responsibility, defensively
clamp invalid values (such as with `std::clamp()` or `std::max(0, ...)`), write
defensive runtime range checks for invariant-bounded values, silently ignore
out-of-bounds writes, or return fallback values (like `0`, `nullptr`, or
`false`). When range bounds are asserted, simplify downstream runtime branches
to test only the non-default condition (e.g., `alpha != 255`). Enforce non-null
member invariants in constructors with `CHECK()` so query accessors can remain
`const` without null checks. Document non-null return contracts in header
declarations. If zero-sized or empty inputs are valid no-ops, handle them first
before asserting non-null state.

**Why.** Implicitly assuming inputs meet constraints without assertions, relying
on comments alone, defensively clamping arguments, writing redundant range
checks for values bounded by invariants, or returning silent fallbacks masks
programmer errors, indexing mistakes, unexpected input formats, and data
corruption as silent no-ops or misleading runtime failures. It introduces
redundant branching, complicates control flow, creates untested dead code paths,
misleads readers into believing invalid states are expected runtime conditions,
and prevents member accessors from being const-qualified. Asserting
preconditions and invariant bounds upfront with (D)CHECK documents API contracts
and ensures contract violations fail fast across test, debug, and production
builds.

## Examples

Bad:

```cpp
// Defensive runtime range check obscures intent when invariants guarantee [0, 255]:
if (is_mask) {
  paint->setColor(argb);
} else if (bitmap_alpha >= 0 && bitmap_alpha < 255) {
  paint->setAlpha(bitmap_alpha);
}

// Defensively clamping caller arguments or ignoring out-of-bounds writes:
uint8_t ByteMatrix::Get(size_t x, size_t y) const {
  const size_t offset = y * width_ + x;
  return offset < bytes_.size() ? bytes_[offset] : 0;
}

// Defensive branching on map extraction or guaranteed child object structure:
for (const auto& key : keys_to_restore) {
  auto node = saved_resource_map.extract(key);
  if (!node.empty()) {
    resource_dict->SetFor(node.key(), std::move(node.mapped()));
  }
}

// Leaving expected buffer size, bit-depth, or enum variant in comments alone:
// Caller is responsible for checking whether `source` is 8 bit-per-pixel.
DataVector<uint32_t> Fill32BppDestStorage(
    const RetainPtr<CFX_DIBBase>& source,
    pdfium::span<const uint32_t> palette) {
  int width = source->GetWidth();
  // ...
}

// Defensive null check in accessor instead of constructor assertion:
ByteString CFPF_SkiaFont::GetFamilyName() {
  if (!face_) {
    return ByteString();
  }
  return face_->GetFamilyName();
}
```

Good:

```cpp
// Assert invariant bounds and simplify runtime check to the non-default condition:
DCHECK_GE(bitmap_alpha, 0);
DCHECK_LE(bitmap_alpha, 255);
if (is_mask) {
  paint->setColor(argb);
} else if (bitmap_alpha != 255) {
  paint->setAlpha(bitmap_alpha);
}

// Assert bounds and indexing invariants at entry:
uint8_t ByteMatrix::Get(size_t x, size_t y) const {
  const size_t offset = y * width_ + x;
  CHECK_LT(offset, bytes_.size());
  return bytes_[offset];
}

// Assert extraction success and validated structure invariants:
for (const auto& key : keys_to_restore) {
  auto node = saved_resource_map.extract(key);
  CHECK(!node.empty());
  resource_dict->SetFor(node.key(), std::move(node.mapped()));
}

// Enforce expected bit depth, enum subsets, and caller preconditions with (D)CHECK:
DataVector<uint32_t> Fill32BppDestStorage(
    const RetainPtr<CFX_DIBBase>& source,
    pdfium::span<const uint32_t> palette) {
  DCHECK_EQ(8, source->GetBPP());
  int width = source->GetWidth();
  // ...
}

// Enforce member invariants in constructor; keep accessor const:
CFPF_SkiaFont::CFPF_SkiaFont(RetainPtr<CFX_Face> face, FX_Charset uCharset)
    : face_(std::move(face)), charset_(uCharset) {
  CHECK(face_);
}
ByteString CFPF_SkiaFont::GetFamilyName() const {
  return face_->GetFamilyName();
}
```
