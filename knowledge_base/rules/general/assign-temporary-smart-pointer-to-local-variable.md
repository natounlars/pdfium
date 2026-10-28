---
name: pdfium/assign-temporary-smart-pointer-to-local-variable
description: When passing raw pointers from temporary smart pointers or handles returned by value, assign them to named local variables instead of chaining .get() in arguments
rubric: readability
severity: nit
---

**Rule.** Assign temporary smart pointers or handle objects (such as
ScopedFPDFBitmap, RetainPtr<T>, or std::unique_ptr<T>) returned by value to a
named local variable instead of chaining .get() directly on the temporary call
expression within function argument lists.

**Why.** Chaining .get() directly on a temporary returned by a function call
inline inside an argument list obscures argument structure, makes nested calls
hard to read, and clouds resource ownership. Assigning to an intermediate local
variable clarifies the lifetime and gives the temporary a descriptive name.

## Examples

Bad:

```cpp
CompareBitmapToPngWithExpectationSuffix(
    RenderPageBitmapWithMatrix(page, bitmap_width, bitmap_height, matrix,
                               rect)
        .get(),
    expectation_png_name);
```

Good:

```cpp
ScopedFPDFBitmap bitmap = RenderPageBitmapWithMatrix(
    page, bitmap_width, bitmap_height, matrix, rect);
CompareBitmapToPngWithExpectationSuffix(bitmap.get(), expectation_png_name);
```
