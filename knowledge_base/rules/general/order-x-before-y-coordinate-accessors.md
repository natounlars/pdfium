---
name: pdfium/order-x-before-y-coordinate-accessors
description: When declaring coordinate accessors or geometry methods in class and struct definitions, place horizontal (X-coordinate) accessors before vertical (Y-coordinate) accessors.
rubric: readability
severity: nit
---

**Rule.** In class and struct declarations, order horizontal
(X-coordinate/width) getters and accessors before vertical (Y-coordinate/height)
getters and accessors. Maintain standard (x, y) spatial ordering consistently
across sibling accessor methods.

**Why.** Placing X-coordinate accessors before Y-coordinate accessors adheres to
standard (x, y) spatial conventions, prevents ordering inconsistencies across
class interfaces, and makes geometric APIs intuitive to scan.

## Examples

Bad:

```cpp
class CPVT_Word {
 public:
  float AscentY() const { return location_.y + ascent_; }
  float DescentY() const { return location_.y + descent_; }
  float CaretX() const { return location_.x + width_; }
};
```

Good:

```cpp
class CPVT_Word {
 public:
  float CaretX() const { return location_.x + width_; }
  float AscentY() const { return location_.y + ascent_; }
  float DescentY() const { return location_.y + descent_; }
};
```
