---
name: pdfium/split-helpers-for-conditionally-used-buffers
description: When helper functions accept scratch or conversion buffers required by only certain processing modes, split into specialized helpers and branch at callers rather than multiplexing unused parameters
rubric: design
severity: should_fix
---

**Rule.** Avoid multiplexing distinct processing modes inside a single helper
function when arguments (such as scratch or conversion buffers) are only needed
for a subset of those modes. Split the helper into specialized functions and
branch at the caller, or perform direct forwarding before allocating and passing
mode-specific buffers.

**Why.** Passing conditionally unused or empty buffers into a multiplexed helper
obscures where caller-side resources are actually consumed and complicates
helper signatures. Branching at callers keeps helper interfaces cohesive,
eliminates dead parameter passing, and makes data flow explicit.

## Examples

Bad:

```cpp
void ForwardRow(uint32_t dest_row,
                pdfium::span<const uint8_t> src_row,
                pdfium::span<uint8_t> row_buffer,
                int width) {
  if (components_ == 4) {
    delegate_->BmpReadScanline(dest_row, src_row);
    return;
  }
  for (int x = 0; x < width; ++x) {
    row_buffer[x * 3 + 0] = src_row[x * 4 + 0];
    row_buffer[x * 3 + 1] = src_row[x * 4 + 1];
    row_buffer[x * 3 + 2] = src_row[x * 4 + 2];
  }
  delegate_->BmpReadScanline(dest_row, row_buffer);
}
```

Good:

```cpp
// Caller branches before invoking specialized helper:
if (components_ == 4) {
  delegate_->BmpReadScanline(dest_row, src_row);
} else {
  Forward3ComponentRow(dest_row, src_row, row_buffer, width);
}

void Forward3ComponentRow(uint32_t dest_row,
                          pdfium::span<const uint8_t> src_row,
                          pdfium::span<uint8_t> row_buffer,
                          int width) {
  CHECK_EQ(components_, 3);
  for (int x = 0; x < width; ++x) {
    row_buffer[x * 3 + 0] = src_row[x * 4 + 0];
    row_buffer[x * 3 + 1] = src_row[x * 4 + 1];
    row_buffer[x * 3 + 2] = src_row[x * 4 + 2];
  }
  delegate_->BmpReadScanline(dest_row, row_buffer);
}
```
