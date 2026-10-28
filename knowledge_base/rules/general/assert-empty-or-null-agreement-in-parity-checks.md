---
name: pdfium/assert-empty-or-null-agreement-in-parity-checks
description: When verifying parity between dual backends or implementations, unconditionally assert that empty, null, or optional states match before comparing non-empty values
rubric: correctness
severity: should_fix
---

**Rule.** When verifying parity or consistency between dual implementations,
backends, or shadow paths (such as FreeType vs. Fontations/Skrifa or AGG vs.
Skia), unconditionally assert that empty, null, or optional presence states
match (e.g., using CHECK_EQ(a.empty(), b.empty()) or CHECK_EQ(a.has_value(),
b.has_value())) before comparing payload values. Do not rely solely on guarded
comparisons (like if (!a.empty() && !b.empty())), which silently ignore
discrepancies where one implementation returns a value while the other returns
empty or null.

**Why.** Guarding parity assertions solely behind non-empty or non-null checks
only verifies values when both backends succeed, silently masking bugs where one
backend produces an output but the alternative backend fails or returns nothing.

## Examples

Bad:

```cpp
pdfium::span<const uint8_t> data = GetData();
rust::String skrifa_result = skrifa::get_glyph_name(
    rust::Slice<const uint8_t>(data.data(), data.size()), glyph_index);
if (!ft_result.IsEmpty() && !skrifa_result.empty()) {
  CHECK_EQ(ft_result, ByteString(skrifa_result.c_str()));
}
```

Good:

```cpp
pdfium::span<const uint8_t> data = GetData();
rust::String skrifa_result = skrifa::get_glyph_name(
    rust::Slice<const uint8_t>(data.data(), data.size()), glyph_index);
CHECK_EQ(ft_result.IsEmpty(), skrifa_result.empty());
if (!ft_result.IsEmpty() && !skrifa_result.empty()) {
  CHECK_EQ(ft_result, ByteString(skrifa_result.c_str()));
}
```
