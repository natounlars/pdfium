---
name: pdfium/prefer-int-over-int32-t
description: When declaring general integer variables, parameters, return types, or scoped enums, prefer plain int over int32_t and omit redundant default underlying types
rubric: readability
severity: should_fix
---

**Rule.** Prefer standard `int` over fixed-width `int32_t` for general internal
variables, struct members, parameters, return types, offsets, lengths, and
indices unless exact bit width guarantees are strictly required. Additionally,
when declaring scoped enums (`enum class` or `enum struct`), omit redundant `:
int` or `: int32_t` underlying type specifiers because scoped enums default to
`int` in C++. Reserve explicitly sized integer types (such as `uint8_t`,
`int16_t`, `uint32_t`, or `int64_t`) for binary file formats, network protocols,
IPC boundaries, fixed-width serialization, or explicit memory packing.

**Why.** Per Google and Chromium C++ style conventions, standard `int` is the
default integer type for general arithmetic, indexing, and offsets. Overusing
`int32_t` creates visual clutter and falsely implies a strict fixed-width
requirement where standard `int` is intended. Furthermore, scoped enums in C++
already default to `int` under the language standard, making `: int` or `:
int32_t` redundant syntax noise unless compact storage or explicit ABI width is
required.

## Examples

Bad:

```cpp
// Redundant underlying type matching the C++ default
enum class Alignment : int32_t {
  kLeft = 0,
  kCenter = 1,
  kRight = 2,
};

enum class Status : int {
  kPending,
  kRunning,
};

// Unnecessary int32_t for internal parameters, return values, and fields
struct ResolvedRun {
  int32_t start;
  int32_t length;
};

static constexpr Alignment ToAlignment(int32_t align);
int32_t CalculateOffset(int32_t start, int32_t count);
```

Good:

```cpp
// Omit default underlying type on scoped enums
enum class Alignment {
  kLeft = 0,
  kCenter = 1,
  kRight = 2,
};

// Explicit underlying types are appropriate when compact storage is needed
enum class Priority : uint8_t {
  kLow,
  kHigh,
};

// Use standard int for general fields, parameters, and return values
struct ResolvedRun {
  int start;
  int length;
};

static constexpr Alignment ToAlignment(int align);
int CalculateOffset(int start, int count);
```
