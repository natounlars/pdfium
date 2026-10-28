---
name: pdfium/precompute-loop-invariant-values
description: When computing loop-invariant expressions, getters, conditions, span views, or strided offsets, hoist them into local variables outside loops and increment offsets incrementally
rubric: safety
severity: should_fix
---

**Rule.** Hoist and precompute loop-invariant expressions, constants,
getter/predicate lookups, boolean conditions, and view constructions outside
loops rather than re-evaluating them on every iteration:

1. **Getters, Lookups, and Conditions**: When checking unchanged properties, enum values, or invariant conditions (e.g. `bidi.OverallDirection() == Direction::kRight`), precompute the result into a named `const bool` or local variable before entering the loop to avoid repeated method dispatch, object traversals, or ref-count churn.
2. **Span and View Accessors**: Hoist invariant span constructions, container accessors (`.span()`, `.writable_span()`, `pdfium::make_span()`), and invariant subrange views (`.subspan()`, `.unsigned_span()`, `.first()`, `.last()`) into a local span variable before the loop and reuse it across iterations.
3. **Invariant Resets**: When a mutated inner variable must be reset to an invariant value on each iteration (such as an invariant quotient or baseline size), compute the invariant value once outside the loop and assign it inside.
4. **Strided Offsets and Incremental Accumulation**: When processing sequential rows, scanlines, or fixed-stride data buffers, precompute the stride step once before the loop (using safe math such as `pdfium::CheckMul()` or `FX_SAFE_SIZE_T`) and increment a running offset accumulator across iterations (e.g. `for (...; safe_row_off += row_stride)` or `offset += step`) rather than re-multiplying the loop index on each iteration.

**Why.** Re-evaluating invariant expressions, re-checking invariant conditions,
recreating span views, and multiplying index offsets inside loop bodies incurs
redundant arithmetic, method dispatch, bounds checks, and smart-pointer
retain/release cycles on every iteration. Hoisting invariant calculations and
maintaining incremental stride accumulators reduces hot-path overhead, clarifies
loop invariants, and simplifies loop bodies with descriptive local variable
names.

## Examples

Bad:

```cpp
// Bad: Re-evaluating invariant conditions and resetting via division inside loop.
for (int i = 0; i < nMaxColors.ValueOrDie(); ++i) {
  uint32_t order = static_cast<int>(nMaxColors.ValueOrDie()) / kNumQuantizedLevels;
  bool is_rtl = (bidi.OverallDirection() == CFX_BidiChar::Direction::kRight);
  ProcessColor(order, is_rtl);
}

// Bad: Recreating span views and recomputing strided offsets inside loop.
for (int y = 0; y < height; ++y) {
  FX_SAFE_SIZE_T safe_row_off = y;
  safe_row_off *= row_stride;
  safe_row_off += off;
  fxcrt::spanmove(dest.writable_span().subspan(safe_row_off.ValueOrDie()),
                  src.span().subspan(safe_row_off.ValueOrDie(), count));
}
```

Good:

```cpp
// Good: Precompute invariant condition and initial order outside loop.
const uint32_t initial_order =
    static_cast<int>(nMaxColors.ValueOrDie()) / kNumQuantizedLevels;
const bool is_overall_rtl =
    bidi.OverallDirection() == CFX_BidiChar::Direction::kRight;
for (int i = 0; i < nMaxColors.ValueOrDie(); ++i) {
  uint32_t order = initial_order;
  ProcessColor(order, is_overall_rtl);
}

// Good: Hoist span views and accumulate strided offsets incrementally.
pdfium::span<uint8_t> dest_span = dest.writable_span();
pdfium::span<const uint8_t> src_span = src.span();
FX_SAFE_SIZE_T safe_row_off = off;
for (int y = 0; y < height; ++y, safe_row_off += row_stride) {
  fxcrt::spanmove(dest_span.subspan(safe_row_off.ValueOrDie()),
                  src_span.subspan(safe_row_off.ValueOrDie(), count));
}
```
