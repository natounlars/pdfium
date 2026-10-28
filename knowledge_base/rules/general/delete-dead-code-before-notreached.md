---
name: pdfium/delete-dead-code-before-notreached
description: When marking unreachable branches or switch cases with NOTREACHED(), remove any dead operational logic preceding NOTREACHED() and collapse equivalent cases
rubric: readability
severity: should_fix
---

**Rule.** Do not retain operational logic or partial fallback statements in
branches or switch cases immediately preceding unreachability assertions like
NOTREACHED(). When a branch or switch case is determined to be unreachable,
replace its entire body with NOTREACHED() and collapse equivalent unreachable
cases into a single NOTREACHED() block.

**Why.** Executing operational logic inside a branch that unconditionally aborts
or terminates with NOTREACHED() creates confusing, contradictory code and
increases maintenance overhead. Removing dead statements clarifies that the path
is genuinely unreachable.

## Examples

Bad:

```cpp
switch (color_type) {
  case EncodedColorType::kGrayscale:
  case EncodedColorType::kGrayscaleWithAlpha: {
    if (libpng_color_type & PNG_COLOR_MASK_COLOR) {
      png_set_rgb_to_gray(png_ptr, 1, 0.299, 0.587);
    }
    NOTREACHED();
  } break;
}
```

Good:

```cpp
switch (color_type) {
  case EncodedColorType::kGrayscale:
  case EncodedColorType::kGrayscaleWithAlpha:
  case EncodedColorType::kIndexedColor:
    // These cases are unreachable because callers only request truecolor decoding.
    NOTREACHED();
    break;
}
```
