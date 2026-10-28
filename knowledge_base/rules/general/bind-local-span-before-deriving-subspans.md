---
name: pdfium/bind-local-span-before-deriving-subspans
description: When deriving, narrowing, or consuming spans in functions, reassign spans directly in place and bind or initialize subspans inline instead of creating redundant aliases or slicing repeatedly
rubric: readability
severity: should_fix
---

**Rule.** When deriving, narrowing, or consuming `pdfium::span` (or
`base::span`) instances in a function:

1. **In-place narrowing/advancing**: When consuming, slicing, or restricting a span parameter (passed by value) or local span across subsequent operations, reassign or advance the span variable directly in place (e.g. `span = span.subspan(...)`, `span = span.first(...)`, or via `fxcrt::spancpy()`). Do not declare redundant local copy/alias variables (e.g. `auto span_copy = span_param;`) or keep temporary size/offset variables to slice repeatedly at downstream call sites.
2. **Binding multiple subspans**: When extracting multiple subspans from the same array, buffer, or container, bind a local `pdfium::span` once (e.g. `pdfium::span<T> my_span = pdfium::make_span(...)`) and derive subspans from it instead of repeatedly reconstructing the span with `pdfium::make_span()` at each call site.
3. **Inline subspan initialization**: When extracting a single subspan, prefix, or suffix from a container or array, initialize the resulting subspan variable directly in a single const expression (e.g. `const auto input = pdfium::span(container).first(...);` or `.subspan(...)`) instead of declaring a mutable span variable and reassigning it across multiple statements.

**Why.** `pdfium::span` is a lightweight, pass-by-value view. Reassigning or
advancing span parameters and local variables directly in place avoids redundant
alias variables and eliminates repetitive span construction and slicing
boilerplate. Initializing subspans inline enforces const-correctness and
prevents unnecessary multi-statement mutable reassignments.

## Examples

Bad:

```cpp
// Redundant local copy of pass-by-value span parameter:
bool ReadBlock(pdfium::span<uint8_t> buffer, FX_FILESIZE offset) {
  auto buffer_span = buffer;
  fxcrt::spancpy(buffer_span, acc_span.subspan(offset, dwRead));
  buffer_span = buffer_span.subspan(dwRead);
  return buffer_span.empty();
}

// Repeated span construction and slicing with temporary size variable:
CalcTextInfo(tempStr, pdfium::make_span(charpos).subspan(1), m_pFont, ...);
device->DrawNormalText(pdfium::make_span(charpos).subspan(1, length), ...);
size_t size = Fx2DSizeOrDie(dest_pitch, height);
fxcrt::Copy(src_buf.first(size), dest_buf);

// Two-step mutable span initialization instead of const inline:
pdfium::span<const uint8_t> input = kGreenPng;
input = input.first(64u);
```

Good:

```cpp
// Advance pass-by-value span parameter directly:
bool ReadBlock(pdfium::span<uint8_t> buffer, FX_FILESIZE offset) {
  fxcrt::spancpy(buffer, acc_span.subspan(offset, dwRead));
  buffer = buffer.subspan(dwRead);
  return buffer.empty();
}

// Bind local span once and narrow in place:
pdfium::span<TextCharPos> charpos_span = pdfium::make_span(charpos);
CalcTextInfo(tempStr, charpos_span.subspan(1), m_pFont, ...);
device->DrawNormalText(charpos_span.subspan(1, length), ...);
src_buf = src_buf.first(Fx2DSizeOrDie(dest_pitch, height));
fxcrt::Copy(src_buf, dest_buf);

// Initialize const subspan directly inline:
const auto input = pdfium::span(kGreenPng).first(64u);
```
