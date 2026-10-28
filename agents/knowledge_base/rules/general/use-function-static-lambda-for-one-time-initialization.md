---
name: pdfium/use-function-static-lambda-for-one-time-initialization
description: When performing one-time or multi-step static initialization, initialize a function-scope static variable with an immediately invoked lambda instead of manual boolean flags
rubric: readability
severity: should_fix
---

**Rule.** Replace manual one-time initialization flags and namespace-scope
globals with a function-scope static variable initialized directly via an
immediately invoked lambda expression (`[] { ... }()`). When one-time
initialization requires multiple statements or conditional logic, encapsulate
the initialization within the lambda body and return the initialized value.

**Why.** Dynamic initialization of function-scope static variables is
thread-safe and guaranteed to execute exactly once on first execution per
standard C++11. Initializing directly via an immediately invoked lambda avoids
boilerplate boolean flags, prevents race conditions from open-coded checks, and
keeps state localized to the narrowest function scope.

## Examples

Bad:

```cpp
bool g_seed_initialized = false;
uint32_t g_seed = 0;

uint32_t GetNextSeed() {
  if (!g_seed_initialized) {
    g_seed = ComputeInitialSeed();
    g_seed_initialized = true;
  }
  return ++g_seed;
}
```

Good:

```cpp
uint32_t GetNextSeed() {
  static uint32_t seed = []() -> uint32_t {
    return ComputeInitialSeed();
  }();
  return ++seed;
}
```
