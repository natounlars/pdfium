---
name: pdfium/core/avoid-redundant-dchecks-on-stock-objects
description: When referencing stock, singleton, or fixed constant objects, do not add redundant DCHECK assertions on their well-defined immutable properties
rubric: readability
severity: should_fix
---

**Rule.** Do not add redundant `DCHECK` or `CHECK` assertions on well-defined,
immutable properties of stock objects, singletons, or fixed constant objects
(such as asserting component counts after comparing against
`CPDF_ColorSpace::GetStockCS()`). Trust the immutable contract of stock objects
at call sites.

**Why.** Stock and singleton objects have fixed, well-known properties
guaranteed by definition. Asserting these static invariants at usage sites adds
visual noise and clutter without testing any dynamic runtime state or catching
real bugs.

## Examples

Bad:

```cpp
if (pdf_colorspace ==
    CPDF_ColorSpace::GetStockCS(CPDF_ColorSpace::Family::kDeviceGray)) {
  DCHECK_EQ(1, pdf_colorspace->CountComponents());
  return JpxDecodeAction::kUseGray;
}
```

Good:

```cpp
if (pdf_colorspace ==
    CPDF_ColorSpace::GetStockCS(CPDF_ColorSpace::Family::kDeviceGray)) {
  return JpxDecodeAction::kUseGray;
}
```
