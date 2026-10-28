---
name: pdfium/document-return-values-on-setter-and-override-functions
description: When declaring functions or classes in headers, document non-obvious return values and failure semantics, including returned previous state and fallback values
rubric: readability
severity: nit
---

**Rule.** In header declarations, document non-obvious return values, failure
semantics, and error conditions. Specifically: (1) for functions returning
previous state or handlers (such as setter, override, or registration APIs),
document what the returned value represents so callers know how to save and
restore state; and (2) for classes and methods that can fail during
initialization or execution, document their failure behavior and whether they
return empty containers, nullptr, std::nullopt, or fallback values on error.

**Why.** Callers and reviewers rely on header declarations to understand API
contracts and side effects without inspecting implementation files. Documenting
previous-state returns ensures callers know how to capture and restore state,
while documenting failure semantics clarifies whether returning empty or
sentinel values is intended error handling or an unhandled failure state.

## Examples

Bad:

```cpp
// Undocumented previous-state return value on setter/override.
TimeFunction FXSYS_SetTimeFunction(TimeFunction func);

// Undocumented failure semantics and error return values.
class CFX_BidiResolver {
 public:
  CFX_BidiResolver(const WideString& text, BaseDirection direction);
  std::vector<ResolvedRun> GetVisualRunsForLine(int start, int length) const;
};
```

Good:

```cpp
// Documented previous-state return value.
// Overrides time functions for testing. Returns the previous override function.
TimeFunction FXSYS_SetTimeFunction(TimeFunction func);

// Documented failure semantics and error return values.
// Wraps ICU's UBiDi engine. Falls back to empty results if ICU fails to initialize.
class CFX_BidiResolver {
 public:
  CFX_BidiResolver(const WideString& text, BaseDirection direction);

  // Extracts visual runs for a line. Returns an empty vector if line limits
  // are invalid or if ICU initialization failed.
  std::vector<ResolvedRun> GetVisualRunsForLine(int start, int length) const;
};
```
