---
name: pdfium/match-member-variable-and-accessor-names
description: When defining member variables and corresponding accessor methods or parameters, maintain consistent naming instead of mixing abbreviated field names with unabbreviated accessors
rubric: readability
severity: nit
---

**Rule.** Keep member variable names consistent with the property names used in
their corresponding accessor methods and parameter names. Avoid mixing
abbreviated member variable names with unabbreviated accessor methods (or vice
versa), and use matching naming stems across getters, setters, parameters, and
fields.

**Why.** Inconsistent naming between member variables and their accessors or
parameters creates confusion when reading class definitions and navigating
between methods and backing fields.

## Examples

Bad:

```cpp
void SetCurrentPosition(uint32_t position) { cur_pos_ = position; }
uint32_t GetCurrentPosition() const { return cur_pos_; }

private:
  uint32_t cur_pos_ = 0;
```

Good:

```cpp
void SetCurrentPosition(uint32_t position) { cur_position_ = position; }
uint32_t GetCurrentPosition() const { return cur_position_; }

private:
  uint32_t cur_position_ = 0;
```
