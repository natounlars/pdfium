---
name: pdfium/disambiguate-setter-names-from-internal-members
description: When defining setter-like methods that calculate internal state rather than directly assigning to a member, name them after their input semantics instead of SetFoo
rubric: readability
severity: should_fix
---

**Rule.** Do not name a method as a direct setter for an existing member field
or getter (such as `SetFoo()` for `foo_` / `GetFoo()`) when it does not directly
assign to that field. Name the method explicitly after its parameter semantics
and coordinate system (such as `SetAbsoluteFoo()` or `SetTransformedFoo()`) to
avoid misleading callers about internal state assignment.

**Why.** Naming a method like a direct setter (`SetFoo()`) when a class already
exposes `GetFoo()` or contains `foo_` creates a false expectation that the
parameter is stored directly. If the method accepts values with different
semantics (such as absolute coordinates instead of internal relative offsets)
and derives internal state, an explicit name clarifies caller contracts and
prevents confusion.

## Examples

Bad:

```cpp
class CPDF_TextObject {
 public:
  pdfium::span<const float> GetCharPositions() const { return char_positions_; }

  // Misleading: takes absolute coordinates and calculates internal offsets
  // instead of directly assigning to `char_positions_`.
  bool SetCharPositions(pdfium::span<const float> char_positions);

 private:
  std::vector<float> char_positions_;
};
```

Good:

```cpp
class CPDF_TextObject {
 public:
  pdfium::span<const float> GetCharPositions() const { return char_positions_; }

  // Clear: name reflects the input parameter's coordinate semantics.
  bool SetAbsolutePositions(pdfium::span<const float> absolute_positions);

 private:
  std::vector<float> char_positions_;
};
```
