---
name: pdfium/normalize-intermediate-elements-before-populating-target
description: When preprocessing intermediate element collections before converting them to a destination container, normalize the intermediate buffer in-place instead of prematurely mutating the target object
rubric: design
severity: should_fix
---

**Rule.** When preprocessing an intermediate collection of elements before
converting them to a destination container or object, normalize the intermediate
elements in-place rather than mutating the destination object early in
special-case branches and clearing the intermediate buffer. Allow the unified
downstream processing loop to construct and populate the final destination
container.

**Why.** Prematurely mutating the destination container in special-case branches
and clearing the intermediate buffer fragments object construction across
multiple code paths and bypasses downstream validation, trailing element
cleanup, and normalization steps. Keeping construction in a single consolidated
pipeline loop ensures consistent state and reduces code duplication.

## Examples

Bad:

```cpp
// Prematurely populating destination and clearing intermediate buffer:
if (points.size() == 1) {
  path.AppendPoint(points.front().point, points.front().type);
  path.AppendPointAndClose(points.front().point, CFX_Path::Point::Type::kLine);
  points.clear();
}
```

Good:

```cpp
// Normalizing intermediate collection and letting the downstream loop populate destination:
if (points.size() == 1) {
  Point& point = points.front();
  point.close_figure = false;
  points.emplace_back(point.point, CFX_Path::Point::Type::kLine,
                      /*close=*/true);
}
```
