---
name: pdfium/no-redundant-vector-zero-init
description: When constructing or sizing std::vector, DataVector, or FixedSizeDataVector with a size argument, do not redundantly zero-fill elements because sizing constructors already value-initialize them to zero
rubric: readability
severity: nit
---

**Rule.** Do not redundantly zero-initialize newly constructed or resized
std::vector, DataVector, or FixedSizeDataVector buffers. Sizing constructors and
resize methods already value-initialize primitive elements to zero, making
subsequent zero-fill calls (such as fxcrt::spanset, std::fill, or memset)
unnecessary.

**Why.** Explicitly zero-filling a buffer immediately after sized vector
construction is redundant dead code that performs an unnecessary extra pass over
memory and clutters the code.

## Examples

Bad:

```cpp
// Sizing constructor already zeroes uint8_t elements; spanset is redundant.
temp_buffer = DataVector<uint8_t>(src_pitch_value);
pdfium::span<uint8_t> result = temp_buffer;
fxcrt::spanset(result, 0);
```

Good:

```cpp
// Sizing constructor already zero-initializes all elements.
temp_buffer = DataVector<uint8_t>(src_pitch_value);
pdfium::span<uint8_t> result = temp_buffer;
fxcrt::spancpy(result, remaining_bytes);
```
