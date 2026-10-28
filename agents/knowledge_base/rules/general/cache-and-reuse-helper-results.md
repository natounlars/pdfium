---
name: pdfium/cache-and-reuse-helper-results
description: Cache and reuse results of repeated helper function calls, handle conversions, accessor chains, or branch expressions in named local variables
rubric: readability
severity: should_fix
---

**Rule.** Store and reuse the results of non-trivial expressions, conversion
helpers, accessor chains, wrapper constructions, or query evaluations in named
local variables instead of repeating evaluations across multiple statements,
loop iterations, or sibling branches. Specifically:
1. **Helper calculations and conversions**: Cache the result of helper functions (e.g., `HardClip()`, coordinate transforms, bounds clamping) or handle conversion functions (e.g., `CPDFPageFromFPDFPage()`) in a local variable rather than re-invoking them across multiple checks, calculations, or function calls.
2. **Accessor chains and iterator queries**: Store repeated getter chains (e.g., `page->GetPageResources()`) or unchanged iterator query results and out-parameters (e.g., `iterator->GetWord(word)`) in local variables instead of repeatedly traversing object graphs or re-querying the iterator.
3. **Shared branch arguments and ternary expressions**: Hoist identical or symmetric argument expressions, ternary null-checks (e.g., `clip_rgn_ ? &clip_rgn_->GetBox() : nullptr`), and wrapper constructions (such as `std::optional` or `pdfium::span` wrappers) out of sibling conditional branches into named local variables before calling branch-specific methods (such as `CompositeMask` vs `CompositeBitmap`).

**Why.** Re-evaluating helper functions, repeating accessor chains, re-invoking
handle conversions, or duplicating non-trivial wrapper/ternary sub-expressions
across multiple statements or branches clutters call sites, increases
maintenance overhead, introduces unnecessary runtime overhead, and can obscure
data flow or risk subtle state inconsistencies. Caching shared results in named
local variables clarifies intent, eliminates duplication, and improves
readability.

## Examples

Bad:

```cpp
// 1. Repeated helper calculation or handle conversion helper:
if (curr_pos == HardClip(curr_pos)) {
  return curr_pos;
}
if (prev_pos.x == curr_pos.x || prev_pos.y == curr_pos.y) {
  return HardClip(curr_pos);
}

CPDF_Page* page = CPDFPageFromFPDFPage(fpdf_page);
if (!page)
  return false;
CPDF_DIB::LoadState ret = source->StartLoadDIBBase(
    false, nullptr, CPDFPageFromFPDFPage(fpdf_page)->GetPageResources().Get(),
    false, CPDF_ColorSpace::Family::kUnknown, false, {0, 0});

// 2. Duplicate branch arguments, ternary wrappers, or repeated iterator query:
if (bitmap->IsMaskFormat()) {
  device_->CompositeMask(
      clip_rgn_ ? &clip_rgn_->GetBox() : nullptr,
      clip_rgn_ ? clip_rgn_->GetMask() : nullptr, byte_order);
} else {
  device_->CompositeBitmap(
      clip_rgn_ ? &clip_rgn_->GetBox() : nullptr,
      clip_rgn_ ? clip_rgn_->GetMask() : nullptr, byte_order);
}

CPVT_Word word;
if (iterator->GetWord(word))
  is_ltr = word.nDirection == CPVT_WordInfo::CPVT_WordDirection::kLeftToRight;
if (use_continuous_formatting && is_ltr) {
  if (iterator->GetWord(word))
    ptNew = CFX_PointF(word.ptWord.x + ptOffset.x, word.ptWord.y + ptOffset.y);
}
```

Good:

```cpp
// 1. Cache helper result and handle conversion once:
const CFX_PointF new_pos = HardClip(curr_pos);
if (curr_pos == new_pos || prev_pos.x == curr_pos.x || prev_pos.y == curr_pos.y) {
  return new_pos;
}

CPDF_Page* page = CPDFPageFromFPDFPage(fpdf_page);
if (!page)
  return false;
RetainPtr<const CPDF_Dictionary> resources = page->GetPageResources();
CPDF_DIB::LoadState ret = source->StartLoadDIBBase(
    false, nullptr, resources.Get(), false,
    CPDF_ColorSpace::Family::kUnknown, false, {0, 0});

// 2. Hoist shared branch arguments and cache query results:
const FX_RECT* clip_rect = clip_rgn_ ? &clip_rgn_->GetBox() : nullptr;
RetainPtr<CFX_DIBitmap> clip_mask = clip_rgn_ ? clip_rgn_->GetMask() : nullptr;
if (bitmap->IsMaskFormat()) {
  device_->CompositeMask(clip_rect, clip_mask, byte_order);
} else {
  device_->CompositeBitmap(clip_rect, clip_mask, byte_order);
}

CPVT_Word word;
bool has_word = iterator->GetWord(word);
bool is_rtl = has_word && word.is_rtl();
if (use_continuous_formatting && !is_rtl && has_word) {
  ptNew = CFX_PointF(word.location().x + ptOffset.x,
                     word.location().y + ptOffset.y);
}
```
