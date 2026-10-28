---
name: pdfium/make-internal-helper-methods-private
description: Make internal helper, intermediate calculation, and query methods private instead of public when encapsulating logic into higher-level methods or when unneeded externally
rubric: readability
severity: should_fix
---

**Rule.** When declaring class member methods or encapsulating lower-level
operations, queries, and calculations into higher-level public functions, keep
internal helper and intermediate calculation methods `private` (or `protected`
if needed by subclasses). Do not expose internal helper methods (such as
intermediate weight, skew, or formatting calculations) in the public interface
when external callers should only use the higher-level consolidated method or
when external access is not required.

**Why.** Exposing internal helper methods in the public interface leaks
implementation details, creates redundant entry points, unnecessarily expands
the class API surface, and risks external callers bypassing validation or
higher-level invariants by depending directly on intermediate calculations.

## Examples

Bad:

```cpp
class CFX_SubstFont {
 public:
  int GetEffectiveSkew(bool is_cid_font) const;
  int GetSubstWeight() const;

  // Internal calculation helpers exposed publicly.
  int GetWeightLevel(size_t index) const;
  int GetSkew() const;
  int GetSkewCJK() const;
};
```

Good:

```cpp
class CFX_SubstFont {
 public:
  int GetEffectiveSkew(bool is_cid_font) const;
  int GetSubstWeight() const;

 private:
  // Internal calculation helpers kept private.
  int GetWeightLevel(size_t index) const;
  int GetSkew() const;
  int GetSkewCJK() const;
};
```
