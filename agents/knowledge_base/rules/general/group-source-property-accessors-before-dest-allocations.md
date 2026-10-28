---
name: pdfium/group-source-property-accessors-before-dest-allocations
description: When extracting dimensions, properties, or buffer pointers from an input object, group all source accessors and assertions together before allocating destination buffers
rubric: readability
severity: nit
---

**Rule.** Group related variable extractions, property accessors, and
precondition assertions from an input or source object together before
initializing destination storage, buffers, or downstream variables. Do not
interleave source property reading with destination buffer allocations or defer
source pointer validation until after destination buffers are created.

**Why.** Keeping source property extractions and their validity checks cohesive
together clarifies input preconditions, avoids allocating destination storage
before verifying input pointers, and improves local readability.

## Examples

Bad:

```cpp
int width = source->GetWidth();
int height = source->GetHeight();
DataVector<uint32_t> dst32_storage(Fx2DSizeOrDie(width, height));
pdfium::span<SkPMColor> dst32_pixels(dst32_storage);

void* buffer = source->GetBuffer();
DCHECK(buffer);
```

Good:

```cpp
int width = source->GetWidth();
int height = source->GetHeight();
void* buffer = source->GetBuffer();
DCHECK(buffer);

DataVector<uint32_t> dst32_storage(Fx2DSizeOrDie(width, height));
pdfium::span<SkPMColor> dst32_pixels(dst32_storage);
```
