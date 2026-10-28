---
name: pdfium/avoid-defensive-oom-fallbacks
description: When allocating memory with std::make_unique, MakeRetain, or containers, do not add null checks or defensive OOM fallbacks
rubric: readability
severity: should_fix
---

**Rule.** Do not write defensive null checks (such as `if (!ptr)` or `if (ptr ==
nullptr)`) or fallback branches to handle out-of-memory (OOM) conditions after
standard heap allocations or container operations (including
`std::make_unique<T>()`, `std::make_unique_for_overwrite<T>()`,
`pdfium::MakeRetain<T>()`, `base::MakeRefCounted<T>()`, `FX_Alloc`,
`FX_Alloc2D`, `FX_AllocUninit`, `FX_AllocUninit2D`, `FX_Realloc`, `std::vector`,
and `FixedSizeDataVector`). PDFium intentionally crashes on OOM by default via
PartitionAlloc and `AllocOrDie`, making these checks dead code. Reserve fallible
allocation checks strictly for operations explicitly using fallible allocators
like `FX_TryAlloc`, `FX_TryAlloc2D`, `FX_TryAllocUninit`, `FX_TryAllocUninit2D`,
or `FX_TryRealloc`.

**Why.** Standard heap allocators and object factory helpers never return
`nullptr` or fail gracefully; they terminate immediately upon memory exhaustion.
Adding defensive null checks or fallback branches clutters the codebase with
unreachable dead code and misleads reviewers into expecting recoverable
allocation failure paths.

## Examples

Bad:

```cpp
// Bad: Null check after infallible std::make_unique or MakeRetain
auto ft_stream = std::make_unique<FXFT_StreamRec>();
if (!ft_stream) {
  return nullptr;  // Dead code: make_unique terminates on OOM
}
ft_stream->descriptor.pointer = this;

// Bad: Defensive fallback branch assuming container allocation could fail gracefully
std::vector<ResolvedRun> visual_runs = ResolveRuns(text);
if (visual_runs.empty()) {
  for (const auto& word : words) {
    PositionWord(*word, false);
  }
} else {
  for (const auto& run : visual_runs) {
    PositionRun(run);
  }
}
```

Good:

```cpp
// Good: Omit redundant null check after infallible allocation
auto ft_stream = std::make_unique<FXFT_StreamRec>();
ft_stream->descriptor.pointer = this;

// Good: Use standard container result directly without dead defensive branches
std::vector<ResolvedRun> visual_runs = ResolveRuns(text);
for (const auto& run : visual_runs) {
  PositionRun(run);
}

// Fallible allocations explicitly use FX_TryAlloc when error recovery is needed:
uint8_t* buffer = FX_TryAlloc(uint8_t, size);
if (!buffer) {
  return false;
}
```
