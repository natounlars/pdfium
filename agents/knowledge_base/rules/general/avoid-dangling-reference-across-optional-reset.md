---
name: pdfium/avoid-dangling-reference-across-optional-reset
description: When resetting a std::optional or clearing a container, avoid holding active local references to contained values across the reset; defer binding or scope lifetimes
rubric: safety
severity: nit
---

**Rule.** Do not call `.reset()` on a `std::optional` or `.clear()` on a
container (such as `std::vector`) while holding an active local reference or
pointer to its contained value (e.g. `.value()` or element references). Limit
the reference's lifetime to an inner block scope `{}` that ends before the
reset, defer binding local references until after reset branches, access
properties directly on the optional or container, or use an RAII scoper (such as
`fxcrt::AutoRestorer`, `AutoReset`, or `AutoOptionalResetter`) to manage reset
on scope exit.

**Why.** Resetting a `std::optional` or clearing a container immediately
destroys the contained elements and invalidates active references or pointers
bound to them. Leaving invalidated references active in scope—even if followed
by an early return—creates dangling references that risk use-after-free,
stale-state bugs, or memory corruption during future refactoring.

## Examples

Bad:

```cpp
// Variant 1: Holding reference across optional reset before early return
const InlineImageContext& context = inline_image_context_.value();
if (context.state != InlineImageContext::State::kLookingForEI) {
  inline_image_context_.reset();
  return;
}

// Variant 2: Reference to optional or container remaining in scope after reset
const ImageContext& img = image_context_.value();
ProcessImage(img);
image_context_.reset();
```

Good:

```cpp
// Option 1: Defer binding reference until after reset branch
if (inline_image_context_->state != InlineImageContext::State::kLookingForEI) {
  inline_image_context_.reset();
  return;
}
const InlineImageContext& context = inline_image_context_.value();

// Option 2: Use an RAII scoper or inner block scope before reset
fxcrt::AutoRestorer<std::optional<InlineImageContext>> restorer(
    &inline_image_context_);

{
  const ImageContext& img = image_context_.value();
  ProcessImage(img);
}
image_context_.reset();
```
