---
name: pdfium/simplify-preprocessor-guards-when-removing-workarounds
description: When removing legacy compiler or platform workarounds from preprocessor guards, evaluate boolean logic to make checks unconditional rather than retaining accidental fallback conditions
rubric: correctness
severity: should_fix
---

**Rule.** When removing legacy compiler or platform compatibility workarounds
structured as `#if !defined(COMPILER) || condition` (or `#if defined(COMPILER)
&& condition`), evaluate the boolean expression rather than retaining the
remaining sub-condition. If the check or assertion was intended to run
unconditionally on modern toolchains and was only guarded as a compiler
workaround, eliminate the preprocessor guard entirely to enable the check
unconditionally.

**Why.** In disjunctions like `#if !defined(COMPILER) || condition`, removing
the legacy compiler check means evaluating `!defined(COMPILER)` to true, making
the condition unconditionally true. Retaining only `#if condition` (such as `#if
defined(NDEBUG)`) inverts or misconfigures the original intent, disabling static
assertions or checks in debug builds across all compilers.

## Examples

Bad:

```cpp
// When removing legacy MSVC workaround from `#if !defined(_MSC_VER) || defined(NDEBUG)`:
#if defined(NDEBUG)
static_assert(std::is_arithmetic<T>::value || std::is_enum<T>::value ||
                  IsFXDataPartitionException<T>::value,
              "Only numeric types allowed in this partition");
#endif
```

Good:

```cpp
// `!defined(_MSC_VER)` evaluates to true; make the static_assert unconditional:
static_assert(std::is_arithmetic<T>::value || std::is_enum<T>::value ||
                  IsFXDataPartitionException<T>::value,
              "Only numeric types allowed in this partition");
```
