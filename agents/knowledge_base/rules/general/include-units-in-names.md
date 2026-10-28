---
name: pdfium/include-units-in-names
description: When naming constants, variables, or parameters representing quantities with units (such as memory sizes or durations), include explicit unit suffixes instead of generic names
rubric: readability
severity: nit
---

**Rule.** When declaring constants, variables, or parameters representing
quantities with units (such as memory sizes, byte counts, durations, time
intervals, or coordinate dimensions), include the explicit unit of measurement
in the identifier name (e.g., `kMaxDecodeBytes` rather than `kMaxDecodeSize`, or
`delay_ms` rather than `delay`). Avoid ambiguous generic terms like `size`,
`length`, `limit`, or `duration` when the unit (such as bytes, bits, elements,
milliseconds, or pixels) is not obvious from context.

**Why.** Omitting units from variable or constant names creates ambiguity about
whether a quantity represents bytes, elements, pixels, milliseconds, or another
measurement unit. Suffixing explicit units clarifies caller expectations and
prevents unit mismatch bugs during calculations or API interactions.

## Examples

Bad:

```cpp
// Bad: Ambiguous units in constant and variable names.
constexpr size_t kMaxDecodeSize = 64 * 1024 * 1024;
constexpr int kDefaultTimeout = 5000;

void ProcessData(const uint8_t* buffer, size_t buffer_length, int delay);
```

Good:

```cpp
// Good: Identifier names specify the unit of measurement.
constexpr size_t kMaxDecodeBytes = 64 * 1024 * 1024;
constexpr int kDefaultTimeoutMs = 5000;

void ProcessData(const uint8_t* buffer, size_t buffer_bytes, int delay_ms);
```
