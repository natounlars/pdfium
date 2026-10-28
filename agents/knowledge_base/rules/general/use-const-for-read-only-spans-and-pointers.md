---
name: pdfium/use-const-for-read-only-spans-and-pointers
description: When declaring parameters, local bindings, or pointers referencing read-only buffers, use const element types like pdfium::span<const T> and const T*
rubric: readability
severity: should_fix
---

**Rule.** When declaring function parameters, local bindings, spans, or pointers
referencing buffers or arrays that are only read from, use const-qualified
element types (such as `pdfium::span<const T>` or `const T*`) rather than
mutable element types (`pdfium::span<T>` or `T*`). Avoid declaring read-only
parameters or input buffer bindings as mutable spans (`pdfium::span<T>`), and do
not use top-level `const pdfium::span<T>` as it only const-qualifies the span
view itself rather than its underlying elements.

**Why.** Using `pdfium::span<const T>` and `const T*` enforces compile-time
const correctness, prevents accidental buffer modifications, clearly
communicates that the data is an input, and allows callers holding const
containers or const spans to pass their data without compilation errors. In
contrast, top-level `const pdfium::span<T>` leaves buffer elements mutable, and
non-const spans or pointers imply that the function or caller may mutate the
underlying memory.

## Examples

Bad:

```cpp
// Bad: Function parameter allows mutation even though elements are only read.
std::map<uint32_t, RetainPtr<const CPDF_Object>> GenerateObjectOverrides(
    pdfium::span<uint32_t> new_obj_nums);

// Bad: Local span and pointer allow mutation of a read-only input buffer.
pdfium::span<uint8_t> src_buf = bitmap->GetBuffer();
uint8_t* src_pos = src_buf.subspan(row * src_pitch).data();
ProcessScanline(src_pos);
```

Good:

```cpp
// Good: Function parameter explicitly enforces read-only access to elements.
std::map<uint32_t, RetainPtr<const CPDF_Object>> GenerateObjectOverrides(
    pdfium::span<const uint32_t> new_obj_nums);

// Good: Explicit const element types enforce read-only access.
pdfium::span<const uint8_t> src_buf = bitmap->GetBuffer();
const uint8_t* src_pos = src_buf.subspan(row * src_pitch).data();
ProcessScanline(src_pos);
```
