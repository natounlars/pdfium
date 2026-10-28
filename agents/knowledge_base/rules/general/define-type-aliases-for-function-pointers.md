---
name: pdfium/define-type-aliases-for-function-pointers
description: When declaring functions, parameters, return types, or wrapper classes that use function pointers, define a named using type alias instead of inlining raw function pointer syntax
rubric: readability
severity: should_fix
---

**Rule.** When accepting, returning, or storing function pointers in functions
or wrapper classes, define a clear `using` type alias (e.g. `using CallbackType
= ReturnType (*)(Args...);`) in the header or enclosing scope rather than
inlining raw function pointer syntax, trailing return types (`auto Func(...) ->
Ret (*)(Args)`), or raw function pointer member variables (`Ret (*var_)(Args)`).
Expose and reuse the named alias consistently across declarations, definitions,
wrapper classes, and call sites.

**Why.** Inlined raw function pointer syntax and trailing function-pointer
return types are difficult to parse and clutter API signatures. Exposing named
type aliases clarifies API contracts, avoids duplicated and error-prone raw
pointer declarations across callers and RAII wrappers, and makes function
signatures and member types easier to read and maintain.

## Examples

Bad:

```cpp
// Header (function declaration):
auto FXSYS_SetTimeFunction(time_t (*func)()) -> time_t (*)();

// Wrapper class:
class ScopedTimeFunction {
 public:
  explicit ScopedTimeFunction(time_t (*func)());
 private:
  time_t (*const old_func_)();
};
```

Good:

```cpp
// Header (function declaration):
using TimeFunction = time_t (*)();
TimeFunction FXSYS_SetTimeFunction(TimeFunction func);

// Wrapper class:
class ScopedTimeFunction {
 public:
  explicit ScopedTimeFunction(TimeFunction func);
 private:
  const TimeFunction old_func_;
};
```
