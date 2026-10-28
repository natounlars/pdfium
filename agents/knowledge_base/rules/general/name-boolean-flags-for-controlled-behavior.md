---
name: pdfium/name-boolean-flags-for-controlled-behavior
description: When naming boolean variables, parameters, fields, or out-parameters, use predicate prefixes, action verbs, or participles instead of bare nouns, caller context, or Hungarian prefixes.
rubric: readability
severity: nit
---

**Rule.** Name boolean variables, parameters, member fields, and out-parameters
with predicate prefixes (such as `is_`, `has_`, `can_`, `should_`, or `did_`),
participles (such as `owned`), or explicit action/behavior phrases (such as
`do_premultiply` or `use_continuous_formatting`) rather than bare entity nouns
(e.g., `owner`, `folder`, `point_path`). Name flags after the specific behavior
they control rather than caller/backend context (e.g., `do_premultiply_` instead
of `skia_active_`). Avoid vague state descriptors (e.g., use
`stroke_already_drawn` instead of `stroke_already_done`) and legacy Hungarian
notation (e.g., `bFoo`).

**Why.** Bare entity nouns imply pointers, objects, or handles rather than
boolean flags. Predicate prefixes and action verbs clearly communicate boolean
intent at declarations, call sites, and condition checks. Naming flags after
their controlled behavior keeps APIs modular and avoids coupling to specific
caller environments.

## Examples

Bad:

```cpp
// Bad: Bare nouns look like object instances; out-param is ambiguous.
bool folder = false;
while (handle->GetNextFile(&filename, &folder)) {}
const bool owner = pMsgControl->IsWndCreated(this);

// Bad: Named after caller/backend context rather than controlled action.
class ScopedPremultiplier {
 public:
  ScopedPremultiplier(RetainPtr<CFX_DIBitmap> bitmap, bool skia_active);
 private:
  const bool skia_active_;
};

// Bad: Legacy Hungarian prefix and vague state names.
bool bContinuous = continuous;
bool stroke_already_done = false;
```

Good:

```cpp
// Good: Predicate prefix or participle clearly conveys a boolean flag.
bool is_folder = false;
while (handle->GetNextFile(&filename, &is_folder)) {}
const bool owned = pMsgControl->IsWndCreated(this);

// Good: Named for the specific internal action/behavior controlled.
class ScopedPremultiplier {
 public:
  ScopedPremultiplier(RetainPtr<CFX_DIBitmap> bitmap, bool do_premultiply);
 private:
  const bool do_premultiply_;
};

// Good: Descriptive action/condition phrases without Hungarian prefixes.
bool use_continuous_formatting = continuous;
bool stroke_already_drawn = false;
```
