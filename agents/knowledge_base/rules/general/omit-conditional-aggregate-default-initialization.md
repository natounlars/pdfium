---
name: pdfium/omit-conditional-aggregate-default-initialization
description: 'When initializing aggregate structs with designated initializers, omit platform-conditional #if guards that only set omitted fields to zero or default values'
rubric: readability
severity: nit
---

**Rule.** When initializing aggregate structs using aggregate or designated
initialization, do not add platform-conditional #if preprocessor guards solely
to set omitted fields to zero or default values. Omit the conditional fields and
rely on C++ aggregate initialization to value-initialize them, adding an
explanatory comment if the implicit default is non-obvious.

**Why.** In C++, aggregate initialization automatically initializes all omitted
members to their in-class default initializers or zero-initializes them. Adding
platform-conditional #if blocks inside initializer lists creates unnecessary
preprocessor clutter for behavior guaranteed by the language.

## Examples

Bad:

```cpp
return {
    .blue = blue,
    .green = green,
    .red = red,
#if BUILDFLAG(IS_APPLE)
    .alpha = 0,
#endif
};
```

Good:

```cpp
// Note that on Apple platforms, .alpha is present and will be initialized to 0.
return {
    .blue = blue,
    .green = green,
    .red = red,
};
```
