---
name: pdfium/access-member-not-moved-param-in-constructor-body
description: When moving by-value constructor parameters into member variables in initializer lists, reference the member variable rather than the moved-from parameter in the constructor body
rubric: correctness
severity: should_fix
---

**Rule.** When taking a sink parameter by value and moving it into a member
variable in the constructor initializer list, always access the initialized
member variable rather than the parameter in the constructor body. Do not
reference the parameter after it has been moved in the initializer list.

**Why.** Moving sink parameters in the initializer list avoids redundant copies
and reference-count overhead. Because member initializers execute before the
constructor body, the parameter is left in a moved-from state, making subsequent
parameter access in the body a use-after-move bug.

## Examples

Bad:

```cpp
CFX_SkiaDeviceDriver::CFX_SkiaDeviceDriver(RetainPtr<CFX_DIBitmap> bitmap)
    : bitmap_(std::move(bitmap)) {
  const int bpp = bitmap->GetBPP();
}
```

Good:

```cpp
CFX_SkiaDeviceDriver::CFX_SkiaDeviceDriver(RetainPtr<CFX_DIBitmap> bitmap)
    : bitmap_(std::move(bitmap)) {
  const int bpp = bitmap_->GetBPP();
}
```
