---
name: pdfium/avoid-divergent-conditionals-for-state
description: When guarding code across related build configurations, avoid divergent preprocessor conditionals that mask invalid state; fix improper caller state transitions instead
rubric: correctness
severity: should_fix
---

**Rule.** Avoid introducing divergent preprocessor conditionals (`#if
defined(...)`) or contradictory branch logic across related build configurations
to mask invalid object states. Investigate and fix improper caller state
transitions at their source, keeping state validation and invariants consistent
across all configurations.

**Why.** Asymmetric condition checks across build configurations often patch
over root-cause bugs, such as invalid state mutations or unexpected caller
sequences. Fixing the caller preserves invariant consistency and prevents subtle
configuration-dependent regressions.

## Examples

Bad:

```cpp
#if defined(CONFIG_OPTION_A)
  if (prior_format == Format::kUnpremultiplied) {
    return;
  }
#endif

#if defined(CONFIG_OPTION_B)
  if (prior_format != Format::kPremultiplied) {
    return;
  }
#endif
```

Good:

```cpp
// Root-cause caller bug resolved; invariant check is identical across builds.
if (prior_format == Format::kUnpremultiplied) {
  return;
}
```
