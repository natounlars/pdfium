---
name: pdfium/prefer-designated-initializers-for-aggregates
description: When initializing aggregate structs or constant parameter tables, prefer C++ designated initializers (`.field = value`) over separate member assignments or positional list-initialization
rubric: readability
severity: should_fix
---

**Rule.** Prefer C++ designated initializers (e.g., `{.field = value, ...}`)
directly at construction when initializing aggregate structs (such as `struct
tm`, `FX_RGB<T>`, or passive data structs) and constant parameter tables. Avoid
default-constructing structs and populating fields via separate subsequent
assignment statements, and avoid positional list-initialization without member
names. Where applicable, declare aggregate instances as `const`; in multi-step
tests or sequential evaluations, enclose independent test cases in scoped
sub-blocks (`{ ... }`) to maintain `const` qualifiers and prevent state
carry-over.

**Why.** Designated initializers make aggregate construction concise,
self-documenting, and declarative at the declaration site. Naming fields
explicitly avoids transposition bugs when structs have multiple members of
identical types, eliminates mutable boilerplate assignments, and automatically
zero-initializes omitted members. Declaring struct instances as `const` within
scoped sub-blocks prevents accidental mutation and isolates independent test
setups.

## Examples

Bad:

```cpp
// Bad: Default-constructing and assigning members in separate statements.
FX_RGB<int> rgb;
rgb.red = scan[2];
rgb.green = scan[1];
rgb.blue = scan[0];

// Bad: Positional list-initialization obscures which value maps to which field.
static constexpr TemplateParams kParams = {0x9b25, 0x7bf7, 0, 0x07f0};

// Bad: Reassigning mutable struct fields across sequential test steps.
tm local_time = {};
local_time.tm_mday = 23;
local_time.tm_hour = 10;
EXPECT_EQ(450, FXSYS_TimeZoneOffsetInMinutes(local_time, utc_time));
```

Good:

```cpp
// Good: Direct construction with designated initializers.
const FX_RGB<int> rgb = {
    .red = scan[2],
    .green = scan[1],
    .blue = scan[0],
};

// Good: Designated initializers make field mappings explicit and prevent transposition bugs.
static constexpr TemplateParams kParams = {
    .tp_ctx = 0x9b25,
    .context_mask = 0x7bf7,
    .val1_shift = 0,
    .val1_context_mask = 0x07f0,
};

// Good: Const designated initializers inside scoped blocks isolate test cases.
{
  const tm local_time = {.tm_hour = 10, .tm_mday = 23};
  EXPECT_EQ(450, FXSYS_TimeZoneOffsetInMinutes(local_time, utc_time));
}
```
