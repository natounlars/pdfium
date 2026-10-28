---
name: pdfium/place-helper-type-aliases-adjacent-to-usage
description: When defining helper type aliases for function signatures or callbacks, place them immediately adjacent to the function declarations that use them rather than at distant locations
rubric: readability
severity: nit
---

**Rule.** When defining helper type aliases (`using Name = ...` or `typedef`)
used by specific functions, callbacks, or interfaces, place the alias
definitions immediately adjacent to (preceding) the function declarations that
use them. Do not place specialized or helper type aliases at arbitrary distant
locations such as the top of a header.

**Why.** Keeping type aliases localized next to the function declarations that
use them improves code readability and discoverability, ensuring readers see
related types and signatures together without navigating across unrelated header
sections.

## Examples

Bad:

```cpp
// At the top of a header far from their usage:
using TimeFunction = time_t (*)();
using LocaltimeFunction = struct tm* (*)(const time_t*);

// ... many lines of unrelated declarations ...

TimeFunction FXSYS_SetTimeFunction(TimeFunction func);
LocaltimeFunction FXSYS_SetLocaltimeFunction(LocaltimeFunction func);
```

Good:

```cpp
// Placed immediately adjacent to the function declarations:
using TimeFunction = time_t (*)();
using LocaltimeFunction = struct tm* (*)(const time_t*);

TimeFunction FXSYS_SetTimeFunction(TimeFunction func);
LocaltimeFunction FXSYS_SetLocaltimeFunction(LocaltimeFunction func);
```
