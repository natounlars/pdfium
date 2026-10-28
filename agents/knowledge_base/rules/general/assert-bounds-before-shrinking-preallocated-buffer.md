---
name: pdfium/assert-bounds-before-shrinking-preallocated-buffer
description: When preallocating a container to an estimated upper bound and writing into it, assert CHECK_LE on the written size before resizing down
rubric: safety
severity: nit
---

**Rule.** When preallocating a container (such as std::vector or DataVector) to
an estimated upper-bound capacity and writing into it, assert CHECK_LE(new_size,
container.size()) before resizing down to the actual written size. Do not call
.resize() to shrink a preallocated buffer without verifying that the written
size does not exceed the container's allocated bound.

**Why.** If writes or offset calculations contain bugs, calling .resize()
unconditionally can mask buffer overruns or inadvertently expand the container.
An explicit CHECK_LE ensures that all writes remained within allocated bounds
and that the resize operation only truncates unused space.

## Examples

Bad:

```cpp
size_t new_size = out + 1 - result.data();
result.resize(new_size);
```

Good:

```cpp
size_t new_size = out + 1 - result.data();
CHECK_LE(new_size, result.size());
result.resize(new_size);
```
