---
name: pdfium/avoid-unnecessary-immediately-invoked-lambda
description: Avoid immediately-invoked lambdas for variable initialization; use direct expressions or ternary operators for simple logic, or extract named helper functions for multi-step calculations
rubric: readability
severity: should_fix
---

**Rule.** Do not use immediately-invoked lambda expressions (IIFEs) for variable
initialization. For simple or conditional initializations, use a direct
expression or ternary conditional operator (`cond ? a : b`). For multi-step
calculations or complex logic, extract the computation into a standalone named
helper function (such as a file-local function in an anonymous namespace or a
private method) with a descriptive name.

**Why.** Immediately-invoked lambdas introduce unnecessary boilerplate and
syntactic noise for simple expressions, and obscure high-level function control
flow when used for multi-step inline calculations. Direct expressions keep
simple initializations concise, while dedicated named helper functions provide
clear self-documenting abstraction boundaries that are easier to read and test.

## Examples

Bad:

```cpp
// Bad: Simple expression wrapped in an IIFE.
const char* checksum = []() {
  return CFX_DefaultRenderDevice::SkiaIsDefaultRenderer()
             ? "7ebec75d95c64b522999a710de76c52c"
             : "f4b36616a7fea81a4f06cc7b01a55ac1";
}();

// Bad: Multi-step calculation inlined into an IIFE.
const uint32_t buf_size = [](uint32_t orig_size, size_t src_size) -> uint32_t {
  constexpr uint32_t kMaxInitialAllocSize = 10000000;
  uint32_t guess_size =
      orig_size ? orig_size : pdfium::checked_cast<uint32_t>(src_size * 2);
  return std::min(guess_size, kMaxInitialAllocSize);
}(orig_size, src_buf.size());
```

Good:

```cpp
// Good: Direct ternary operator for simple initialization.
const char* checksum = CFX_DefaultRenderDevice::SkiaIsDefaultRenderer()
                           ? "7ebec75d95c64b522999a710de76c52c"
                           : "f4b36616a7fea81a4f06cc7b01a55ac1";

// Good: Multi-step calculation extracted to a descriptive named helper.
uint32_t EstimateFlateUncompressBufferSize(uint32_t orig_size,
                                           size_t src_size) {
  constexpr uint32_t kMaxInitialAllocSize = 10000000;
  uint32_t guess_size =
      orig_size ? orig_size : pdfium::checked_cast<uint32_t>(src_size * 2);
  return std::min(guess_size, kMaxInitialAllocSize);
}

const uint32_t buf_size =
    EstimateFlateUncompressBufferSize(orig_size, src_buf.size());
```
