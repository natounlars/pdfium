---
name: pdfium/pass-make-unique-inline-when-sinking-ownership
description: When transferring ownership of a newly created object to a function or setter, pass std::make_unique inline instead of using a single-use local variable and std::move
rubric: readability
severity: nit
---

**Rule.** Pass std::make_unique<T>(...) directly as an inline argument to
functions, setters, or container methods that take ownership of a
std::unique_ptr, rather than assigning it to a temporary single-use local
variable and passing std::move(var).

**Why.** Inlining std::make_unique<T>(...) at ownership transfer sinks avoids
unnecessary intermediate local variables and boilerplate std::move() calls,
making the call site cleaner and more idiomatic.

## Examples

Bad:

```cpp
auto driver = std::make_unique<CFX_SkiaDeviceDriver>(recorder.get());
SetDeviceDriver(std::move(driver));
```

Good:

```cpp
SetDeviceDriver(std::make_unique<CFX_SkiaDeviceDriver>(recorder.get()));
```
