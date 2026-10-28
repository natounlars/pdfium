---
name: pdfium/no-code-after-preprocessor-error
description: 'When placing #error directives in conditional preprocessor blocks, do not place macro definitions or other code after #error in the same branch'
rubric: readability
severity: nit
---

**Rule.** Do not place macro definitions (`#define`), `#undef`, or any other
declarations or code after a preprocessor `#error` directive within the same
`#if`, `#elif`, or `#else` conditional compilation block. Because `#error`
immediately halts compilation when evaluated, any subsequent directives or code
in that branch are unreachable dead code.

**Why.** An `#error` directive immediately terminates compilation with a fatal
diagnostic when the preprocessor reaches it. Any macro definitions, `#include`
directives, or code following `#error` in the same conditional branch can never
be compiled or used, serving only as dead code that confuses readers about
configuration states.

## Examples

Bad:

```cpp
#if defined(ADDRESS_SANITIZER)
#error "ASAN checks must be performed using PartitionAlloc implementation"
#define UNOWNED_PTR_DANGLING_CHECKS
#endif
```

Good:

```cpp
#if defined(ADDRESS_SANITIZER)
#error "ASAN checks must be performed using PartitionAlloc implementation"
#endif
```
