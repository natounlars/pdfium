---
name: pdfium/document-caller-preconditions-in-header-comments
description: When declaring functions with caller preconditions, parameter constraints, or valid ranges, document requirements, rationale, and CHECK failure behavior in header comments
rubric: readability
severity: should_fix
---

**Rule.** When declaring functions or methods with caller preconditions—such as
required object formats, initialized states, minimum span or buffer capacities,
non-obvious parameter constraints, or valid value ranges (such as invariants
enforced via `CHECK()` or `DCHECK()`)—explicitly document those requirements and
their rationale in header comments above the declaration. Additionally,
especially for functions returning `bool` or a status code, document the
violation failure mode (such as implementations enforcing preconditions via
`CHECK` rather than returning `false` or an error status) so callers understand
the contract without inspecting internal implementation logic.

**Why.** Callers and maintainers inspect header declarations to understand an
API's valid inputs and failure modes without reading internal implementation
logic. C++ type signatures cannot express runtime preconditions or assertion
behavior. Documenting required formats, buffer sizes, parameter bounds,
rationale, and whether violations cause fatal assertions or return error codes
prevents caller misuse, unexpected runtime crashes, and accidental violations of
internal assumptions.

## Examples

Bad:

```cpp
// Variant 1: Undocumented buffer capacity, format, and assertion failure mode.
// Builds a new palette from the source image.
static void BuildPaletteFrom1BppSource(
    const RetainPtr<const CFX_DIBBase>& source,
    pdfium::span<FX_ARGB> palette_span);

// Multiplies the device by an alpha mask, returning `true` on success.
// `mask` must be of format `FXDIB_Format::k8bppMask`.
virtual bool MultiplyAlphaMask(RetainPtr<const CFX_DIBitmap> mask) = 0;

// Variant 2: Undocumented parameter bounds enforced by internal assertions.
// In header:
void SetMaxUndoItems(size_t items);
// In implementation:
void UndoStack::SetMaxUndoItems(size_t items) {
  CHECK_GE(items, kMinEditUndoMaxItems);
  max_undo_items_ = items;
}
```

Good:

```cpp
// Variant 1: Explicitly documents preconditions, format, span capacity, and failure mode.
// Builds a new palette with a size of `CFX_DIBBase::kPaletteSize` from the
// existing palette of `source`.
// Caller preconditions:
// `source`       - Must have format `FXDIB_Format::k1bppRgb` and a valid palette.
// `palette_span` - Must have size `CFX_DIBBase::kPaletteSize` to hold the palette.
static void BuildPaletteFrom1BppSource(
    const RetainPtr<const CFX_DIBBase>& source,
    pdfium::span<FX_ARGB> palette_span);

// Multiplies the device by an alpha mask, returning `true` on success.
// Implementations CHECK the following conditions:
// - `mask` must be of format `FXDIB_Format::k8bppMask`.
virtual bool MultiplyAlphaMask(RetainPtr<const CFX_DIBitmap> mask) = 0;

// Variant 2: Documents parameter lower bound and rationale in header comment.
// `items` must be at least `kMinEditUndoMaxItems` because ReplaceSelection()
// inserts that many items into the queue and they must all fit.
void SetMaxUndoItemsForTest(size_t items);
```
