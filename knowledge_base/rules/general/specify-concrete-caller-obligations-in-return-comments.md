---
name: pdfium/specify-concrete-caller-obligations-in-return-comments
description: When documenting function return values and caller obligations, specify the concrete downstream functions or actions required instead of vague phrasing like 'do more work'
rubric: readability
severity: nit
---

**Rule.** When documenting function return values and caller obligations,
explicitly specify the concrete actions, conditions, or downstream functions
that callers must invoke. Avoid vague phrasing such as 'caller needs to do more
work' or 'caller is responsible for further processing' that leaves the required
API workflow ambiguous.

**Why.** Ambiguous comments regarding caller obligations obscure the API
contract and expected control flow, forcing developers to inspect implementation
internals or downstream call sites to determine what functions must be invoked
with the returned value.

## Examples

Bad:

```cpp
// Returns false when no further work is required by the caller. Otherwise,
// returns true and the caller needs to use that to do more work.
uint8_t CompositePixelCommon(const PixelInput& input, PixelOutput& output);
```

Good:

```cpp
// Returns 0 when no further work is required by the caller. Otherwise, returns
// `src_alpha` and the caller needs to use that to call one of the
// CompositePixelBgra2Bgra*Blend() functions.
uint8_t CompositePixelCommon(const PixelInput& input, PixelOutput& output);
```
