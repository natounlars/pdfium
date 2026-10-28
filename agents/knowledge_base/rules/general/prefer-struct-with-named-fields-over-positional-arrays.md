---
name: pdfium/prefer-struct-with-named-fields-over-positional-arrays
description: When representing, returning, or transforming semantically distinct components like colors or coordinates, prefer named-field structs and direct braced initialization over positional std::array containers and indexed loops
rubric: readability
severity: should_fix
---

**Rule.** When representing, grouping, or returning fixed data with semantically
distinct components (such as color channels in FX_RGB/FX_RGBA/FX_CMYK_STRUCT or
coordinates/dimensions in CFX_Point/CFX_Size/CFX_Rect), use a struct with named
member fields rather than generic positional containers like `std::array` or
C-style arrays. Access components via named fields (`.red`, `.green`, `.x`,
`.y`) instead of numerical indices. Additionally, when constructing, scaling, or
converting these structs, initialize the result directly using braced member
expressions (e.g., `{int_results.red * kScale, ...}`) rather than copying fields
into temporary `std::array` containers or using indexed loops.

**Why.** Using structs with descriptive named members eliminates ambiguous
numeric indexing (`[0]`, `[1]`, `[2]`), prevents component-swapping bugs, and
self-documents data semantics in function signatures. Initializing structs
directly via braced expressions preserves type safety, eliminates loop
boilerplate, and avoids array indexing errors on fixed-arity structures.

## Examples

Bad:

```cpp
// Bad: returning generic positional std::array for semantic components (RGB channels).
std::array<float, 3> AdobeCmykToStandardRgb(float c, float m, float y, float k);

// Call site accesses channels via positional indices:
auto rgb = AdobeCmykToStandardRgb(c, m, y, k);
float r = rgb[0];
float g = rgb[1];
float b = rgb[2];

// Bad: transforming struct fields using temporary std::array and an indexed loop.
std::array<float, 3> results;
for (size_t i = 0; i < 3; ++i) {
  results[i] = int_results[i] * kToFloat;
}
return results;
```

Good:

```cpp
// Good: returning a struct with named member fields.
FX_RGB_STRUCT<float> AdobeCmykToStandardRgb(float c, float m, float y, float k);

// Call site accesses channels via descriptive member names:
auto rgb = AdobeCmykToStandardRgb(c, m, y, k);
float r = rgb.red;
float g = rgb.green;
float b = rgb.blue;

// Good: directly initializing the struct using braced member expressions.
return {
    int_results.red * kToFloat,
    int_results.green * kToFloat,
    int_results.blue * kToFloat,
};
```
