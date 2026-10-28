---
name: pdfium/document-differing-coordinate-origins-and-axes
description: When comparing, converting, or asserting bounding box coordinates across graphics libraries with differing origin conventions, document coordinate system differences explaining inverted axes or sign negations
rubric: readability
severity: nit
---

**Rule.** When comparing, converting, or asserting bounding box or rect
coordinates across libraries or subsystems with differing coordinate conventions
(such as inverted Y-axes, top-left vs. bottom-left origins, or 1-pt scaling),
document the coordinate origin and axis differences in inline comments.
Explaining non-obvious transformations (such as sign negations or mapping top
bounds to bottom fields) makes it clear that the coordinate inversion is
intentional rather than a bug.

**Why.** Different graphics backends (e.g., FreeType, Skia, AGG) and PDF
coordinate spaces (PDF User Space vs. Device Space) use different origin
conventions and vertical axis orientations. Without explanatory comments,
coordinate transformations that negate axes or swap top and bottom bounds appear
to be logic errors or copy-paste mistakes.

## Examples

Bad:

```cpp
// Skia bounds are 1-pt based, so scale by units per em.
float upem = GetUnitsPerEm();
CHECK_EQ(ft_result.left, static_cast<int32_t>(bounds.fLeft * upem));
CHECK_EQ(ft_result.bottom, -static_cast<int32_t>(bounds.fTop * upem));
CHECK_EQ(ft_result.right, static_cast<int32_t>(bounds.fRight * upem));
CHECK_EQ(ft_result.top, -static_cast<int32_t>(bounds.fBottom * upem));
```

Good:

```cpp
// Skia bounds have different origins, and are 1-pt based, so scale by
// units per em.
float upem = GetUnitsPerEm();
CHECK_EQ(ft_result.left, static_cast<int32_t>(bounds.fLeft * upem));
CHECK_EQ(ft_result.bottom, -static_cast<int32_t>(bounds.fTop * upem));
CHECK_EQ(ft_result.right, static_cast<int32_t>(bounds.fRight * upem));
CHECK_EQ(ft_result.top, -static_cast<int32_t>(bounds.fBottom * upem));
```
