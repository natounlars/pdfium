---
name: pdfium/place-shared-test-helper-macros-in-testing-headers
description: When defining shared test expectation or assertion helper macros, place them in common testing headers rather than locally inside test source files
rubric: design
severity: should_fix
---

**Rule.** Define reusable test helper macros (such as custom expectation or
assertion wrappers like EXPECT_NEAR_THREE_PLACES) in shared testing headers
(e.g. testing/embedder_test.h or testing/test_support.h) rather than locally
inside individual test .cpp source files. Do not attempt to scope helper macros
by placing #define directives inside anonymous namespaces, as preprocessor
macros do not respect C++ namespace boundaries.

**Why.** Preprocessor macros ignore C++ namespaces and have global file scope
even when defined inside anonymous namespaces. Placing reusable test expectation
and assertion helpers in centralized test headers avoids duplication across test
translation units and keeps test support infrastructure consistent.

## Examples

Bad:

```cpp
// fpdfsdk/fpdf_text_embeddertest.cpp
namespace {
#define EXPECT_NEAR_THREE_PLACES(a, b) EXPECT_NEAR((a), (b), 0.001)
}  // namespace
```

Good:

```cpp
// testing/embedder_test.h
#define EXPECT_NEAR_THREE_PLACES(a, b) EXPECT_NEAR((a), (b), 0.001)

// fpdfsdk/fpdf_text_embeddertest.cpp
#include "testing/embedder_test.h"
```
