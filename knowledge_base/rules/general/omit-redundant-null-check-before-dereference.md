---
name: pdfium/omit-redundant-null-check-before-dereference
description: Omit redundant CHECK or DCHECK null or presence assertions immediately preceding unconditional pointer dereferences, dereferencing assertions, or std::optional::value() calls
rubric: readability
severity: blocking
---

**Rule.** Do not add redundant null or presence assertions (such as
`CHECK(ptr)`, `DCHECK(ptr)`, `CHECK_NE(ptr, nullptr)`, or
`CHECK(opt.has_value())`) immediately prior to unconditional pointer
dereferences (`ptr->`, `*ptr`), dereferencing assertions (e.g.
`CHECK(ptr->Method())`), or self-checking accessors like `opt.value()`. Rely on
unconditional dereferences to fail on null directly, use a single assertion on
the required property, or access `.value()` directly without preceding presence
assertions.

**Why.** Dereferencing a null pointer immediately triggers a fatal crash on all
supported platforms, and `std::optional::value()` already verifies that the
optional contains a value. Preceding an unconditional dereference or compound
assertion with explicit null or `has_value()` checks introduces visual noise,
code bloat, and redundant branching without providing additional safety or
diagnostic value. Reserve explicit assertions for cases where dereferencing is
conditional or distant.

## Examples

Bad:

```cpp
// Redundant null check before unconditional dereference:
CHECK(doc);
RetainPtr<CPDF_Dictionary> root_dict = doc->GetMutableRoot();

// Redundant null check before dereferencing assertion:
CHECK(pObj);
CHECK(pObj->IsDictionary() || pObj->IsStream());

// Redundant presence check before .value():
CHECK(opt_context.has_value());
Context& context = opt_context.value();
```

Good:

```cpp
// Direct unconditional dereference:
RetainPtr<CPDF_Dictionary> root_dict = doc->GetMutableRoot();

// Single assertion on the required property:
CHECK(pObj->IsDictionary() || pObj->IsStream());

// Direct .value() access:
Context& context = opt_context.value();
```
