---
name: pdfium/remove-forwarding-type-aliases-when-extracting-types
description: When extracting a nested class or interface into a standalone type, update references directly to the new type and remove redundant forwarding type aliases
rubric: readability
severity: should_fix
---

**Rule.** When extracting a nested class, struct, or interface into a standalone
type, update method signatures, variables, and callers to reference the new
standalone type directly. Do not retain transitional or redundant nested
forwarding type aliases (e.g. `using Delegate = FooDelegate;` or `typedef
FooDelegate Delegate;`) in the enclosing class definition.

**Why.** Leaving forwarding type aliases in the enclosing class introduces
unnecessary indirection and leaves transitional boilerplate in the public
interface. When caller churn is contained within the project, referencing the
extracted standalone type directly simplifies class definitions and keeps naming
consistent.

## Examples

Bad:

```cpp
class BmpDecoder {
 public:
  using Delegate = BmpDecoderDelegate;

  static std::unique_ptr<ProgressiveDecoderContext> StartDecode(
      Delegate* pDelegate);
};
```

Good:

```cpp
class BmpDecoder {
 public:
  static std::unique_ptr<ProgressiveDecoderContext> StartDecode(
      BmpDecoderDelegate* pDelegate);
};
```
