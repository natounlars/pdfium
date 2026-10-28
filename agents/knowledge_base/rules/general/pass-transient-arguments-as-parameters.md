---
name: pdfium/pass-transient-arguments-as-parameters
description: When handling transient data, scratch buffers, or single-use arguments across class methods, pass them explicitly as parameters rather than storing them as member variables
rubric: design
severity: should_fix
---

**Rule.** Do not store transient, single-use, or operation-specific arguments,
temporary state, or scratch buffers as class member variables. Declare scratch
buffers and transient variables locally within the calling method and pass them
directly (e.g., as function arguments, references, or `pdfium::span`) down the
call chain to helper methods.

**Why.** Storing transient values or per-call scratch buffers as class members
unnecessarily bloats the object's memory footprint, prolongs heap retention,
pollutes persistent state, creates implicit state coupling, and complicates
lifecycle and re-entrancy management. Scoping data locally and passing it
explicitly makes lifetimes clear and avoids stale state.

## Examples

Bad:

```cpp
// Variant 1: Storing temporary operation parameter in a class member variable
class ImageDecoder {
  LoadState Load() {
    if (HasCustomSize()) {
      levels_to_skip_ = CalculateLevelsToSkip();
    }
    return CreateDecoder();
  }
  LoadState CreateDecoder();
  int levels_to_skip_ = 0;
};

// Variant 2: Storing transient scratch buffer in a class member variable
class SkiaBmpContext {
  void ForwardRow(uint32_t dest_row, pdfium::span<const uint8_t> src_row, int width) {
    delegate_->BmpReadScanline(dest_row, pdfium::span(row_buffer_));
  }

  std::vector<uint8_t> row_buffer_;
};
```

Good:

```cpp
// Variant 1: Passing temporary operation parameter explicitly to helper method
class ImageDecoder {
  LoadState Load() {
    int levels_to_skip = 0;
    if (HasCustomSize()) {
      levels_to_skip = CalculateLevelsToSkip();
    }
    return CreateDecoder(levels_to_skip);
  }
  LoadState CreateDecoder(int levels_to_skip);
};

// Variant 2: Scoping scratch buffer locally and passing as span parameter
class SkiaBmpContext {
  void ContinueDecode() {
    std::vector<uint8_t> row_buffer(dst_row_bytes);
    ForwardRow(dest_row, src_row, row_buffer, width);
  }

  void ForwardRow(uint32_t dest_row,
                  pdfium::span<const uint8_t> src_row,
                  pdfium::span<uint8_t> row_buffer,
                  int width) {
    delegate_->BmpReadScanline(dest_row, row_buffer);
  }
};
```
