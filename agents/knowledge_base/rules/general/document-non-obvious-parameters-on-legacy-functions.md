---
name: pdfium/document-non-obvious-parameters-on-legacy-functions
description: When declaring or documenting functions with non-obvious parameters or boolean flags, explain what true and false signify and distinguish caller configuration from internal bypasses
rubric: readability
severity: should_fix
---

**Rule.** When declaring or modifying functions or constructors with non-obvious
parameters (such as boolean mode flags, formatting switches, or numeric
thresholds), add doc comments on the declaration explaining their purpose, valid
values, and constraints. For boolean flags whose semantics are not self-evident
from their name, explicitly document what both `true` and `false` signify (e.g.,
what condition `true` enables or returns, and what `false` assumes or falls back
to). Additionally, when a parameter enables an optimization or feature with
internal exceptions, clearly distinguish caller-controlled configuration from
internal per-item bypasses or overrides rather than phrasing it as if the
parameter itself is disabled.

**Why.** A parameter name alone often fails to clarify what semantics are
selected (such as whether `true` or `false` is the default behavior or
fallback), what constraints apply, or what side effects occur. Furthermore,
conflating caller-controlled configuration flags with internal fallback logic
confuses callers about what arguments to provide and leads to misconfiguration
or incorrect assumptions during refactoring. Documenting parameter semantics in
header declarations allows callers to pass the correct arguments without
inspecting the implementation.

## Examples

Bad:

```cpp
// Undocumented boolean parameter whose true/false semantics are not obvious:
uint32_t GetUserPermissions(bool get_owner_perms) const;

// Ambiguous comment conflating caller flag with internal bypass:
// `use_continuous_formatting`: When true, groups consecutive words on the same
// line into a single text rendering string. Reduces AP stream size but is
// disabled for RTL words where positioning is required.
ByteString GenerateEditAP(IPVT_FontMap* font_map,
                          const CFX_PointF& offset,
                          bool use_continuous_formatting);
```

Good:

```cpp
// Documented boolean parameter explaining true/false semantics:
// Returns user permissions for the document. When `get_owner_perms` is true,
// returns full permissions if unlocked by the owner; otherwise returns user permissions.
uint32_t GetUserPermissions(bool get_owner_perms) const;

// Clear doc comment distinguishing caller flag from internal bypass:
// `use_continuous_formatting`: When true, attempts to group consecutive words
// on the same line into a single text rendering string to reduce the generated
// AP stream size. This optimization is internally bypassed for individual RTL
// words where precise positioning is required.
ByteString GenerateEditAP(IPVT_FontMap* font_map,
                          const CFX_PointF& offset,
                          bool use_continuous_formatting);
```
