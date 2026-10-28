---
name: pdfium/return-default-constructed-instances-on-early-exit
description: When returning on early-exit or failure paths, return default-constructed instances directly instead of returning empty local variables declared at outer scope
rubric: readability
severity: nit
---

**Rule.** When returning on an early-exit, error, or failure path, return a
default-constructed instance directly (such as `return ByteString();` or `return
{};`) rather than returning an uninitialized or default-initialized local
variable declared at outer function scope.

**Why.** Returning a default-constructed instance directly makes the bailout
value explicit and self-contained at the return site, avoiding coupling early
exits to outer-scope local variables and preventing accidental return of
partially mutated state.

## Examples

Bad:

```cpp
ByteString csFontName;
if (!pdfium::IsUser32AndGdi32Available()) {
  return csFontName;
}
// ...
return csFontName;
```

Good:

```cpp
ByteString csFontName;
if (!pdfium::IsUser32AndGdi32Available()) {
  return ByteString();
}
// ...
return csFontName;
```
