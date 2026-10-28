---
name: pdfium/separate-mutations-from-getter-queries
description: When designing helper functions, avoid combining side-effecting mutations with getter queries; separate mutating operations and getters into distinct functions
rubric: design
severity: nit
---

**Rule.** Do not combine side-effecting mutations with query or getter
operations into single composite helper functions (such as GetFooAndTrim()).
Separate mutating operations (such as TrimFoo()) and queries (such as GetFoo())
into distinct functions so callers can compose, reuse, or conditionally invoke
them independently.

**Why.** Bundling mutations and queries into composite helpers violates single
responsibility, hinders code reuse when only query or mutation is needed, and
forces callers to write awkward conditional helper dispatches or execute
unwanted side effects.

## Examples

Bad:

```cpp
// Bad: Composite helper combines mutation with query retrieval.
std::pair<WideString, WideString> GetNodeLimitsAndTrim(CPDF_Array* limits);

auto [left, right] = mutate ? GetNodeLimitsAndTrim(limits)
                            : GetNodeLimits(limits);
```

Good:

```cpp
// Good: Mutating operation and getter query are separate functions.
void TrimNodeLimits(CPDF_Array* limits);
std::pair<WideString, WideString> GetNodeLimits(CPDF_Array* limits);

if (mutate) {
  TrimNodeLimits(limits);
}
auto [left, right] = GetNodeLimits(limits);
```
