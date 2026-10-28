---
name: pdfium/no-random-engines-use-fx-random
description: When generating pseudorandom numbers or populating random buffers, use FX_Random::Fill() on a span instead of <random> engines or manual FX_Random::Generate() loops
rubric: readability
severity: should_fix
---

**Rule.** Use PDFium's static `FX_Random::Fill()` (`core/fxcrt/fx_random.h`)
with a `pdfium::span<uint32_t>` to generate pseudorandom numbers or populate
buffers. Do not use standard library engines or generators from `<random>` (such
as `std::mt19937`, `std::default_random_engine`, or `std::random_device`).
Additionally, avoid instantiating `FX_Random` generator instances or calling
`Generate()` in manual loops.

**Why.** Standard library `<random>` engines are banned by the Chromium/PDFium
C++ style guide. `FX_Random::Fill()` is PDFium's standard cross-platform helper
that encapsulates generator lifecycle and seeding to populate a span with 32-bit
unsigned integers in a single call, avoiding generator instance boilerplate and
manual generation loops.

## Examples

Bad:

```cpp
// Variant 1: Banned <random> engines
#include <random>

std::mt19937 gen(std::random_device{}());
char tag_char = 'A' + (gen() % 26);

// Variant 2: Instantiating FX_Random and calling Generate() in a loop
ByteString tag;
FX_Random random;
for (int i = 0; i < kTagLength; ++i) {
  tag += 'A' + (random.Generate() % 26);
}
```

Good:

```cpp
// Variant 1: Generating random values via FX_Random::Fill()
#include <array>
#include "core/fxcrt/fx_random.h"

std::array<uint32_t, 1> random_num;
FX_Random::Fill(random_num);
char tag_char = 'A' + (random_num[0] % 26);

// Variant 2: Populating a buffer/span in one call
std::array<uint32_t, kTagLength> random_nums;
FX_Random::Fill(random_nums);
for (uint32_t num : random_nums) {
  tag += 'A' + (num % 26);
}
```
