---
name: pdfium/deps/gate-hooks-on-checkout-condition
description: When adding or updating gclient hooks in DEPS for conditional toolchains or dependencies, ensure the hook dictionary specifies the matching condition entry
rubric: correctness
severity: blocking
---

**Rule.** When adding or modifying `hooks` in `DEPS` for conditionally fetched
toolchains, dependencies, or platforms (such as `checkout_rust`,
`checkout_android`, or `checkout_v8`), ensure the hook dictionary includes the
corresponding `'condition'` entry matching the checkout variable. Do not leave
hooks unconditional if the underlying tools, scripts, or directories they
execute are only conditionally synchronized.

**Why.** Hooks without a `'condition'` entry execute unconditionally during
`gclient sync`. If a toolchain or dependency is gated behind a custom checkout
variable or platform condition, running its hook unconditionally causes sync
failures on CI bots and checkouts where the dependency is not fetched.

## Examples

Bad:

```cpp
hooks = [
  {
    'name': 'rust',
    'pattern': '.',
    'action': ['python3', 'tools/rust/update_rust.py'],
  },
]
```

Good:

```cpp
hooks = [
  {
    'name': 'rust',
    'pattern': '.',
    'action': ['python3', 'tools/rust/update_rust.py'],
    'condition': 'checkout_rust',
  },
]
```
