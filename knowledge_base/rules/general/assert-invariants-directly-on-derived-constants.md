---
name: pdfium/assert-invariants-directly-on-derived-constants
description: When validating derived constants or variables with static_assert or assertions, test the target value directly and align explanatory failure messages with the asserted condition.
rubric: readability
severity: should_fix
---

**Rule.** In `static_assert` statements and runtime assertions (`CHECK`,
`DCHECK`), assert required invariants directly on the target derived constant or
variable (e.g. `kQuarterSize > 0`) rather than checking indirect prerequisite
conditions on source inputs (e.g. `kFullSize >= 4`). Additionally, ensure that
any accompanying failure message or comment directly matches the asserted
condition and variables rather than referencing mismatched intermediate
thresholds.

**Why.** Asserting directly on derived constants or target variables explicitly
documents the exact invariant required by downstream code, eliminating indirect
arithmetic reasoning and preventing latent bugs if derivation formulas change.
Keeping failure messages and comments aligned with the asserted condition avoids
confusing reviewers and maintainers during refactoring.

## Examples

Bad:

```cpp
constexpr size_t kFullSize = kFontSizeSteps.size();
constexpr size_t kQuarterSize = kFullSize / 4;

// Bad: Asserts an indirect input condition rather than the target invariant.
static_assert(
    kFullSize >= 4,
    "kFontSizeSteps.size() must be at least 4 to ensure kQuarterSize != 0.");

// Bad: Condition tests derived variable but message refers to mismatched threshold.
static_assert(kQuarterSize > 0,
              "kFontSizeSteps.size() must be at least 4 to ensure valid size.");
```

Good:

```cpp
constexpr size_t kFullSize = kFontSizeSteps.size();
constexpr size_t kQuarterSize = kFullSize / 4;

// Good: Asserts directly on the derived constant with matching explanation.
static_assert(kQuarterSize > 0,
              "kQuarterSize must be non-zero for font step calculations.");
```
