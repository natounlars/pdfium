---
name: pdfium/document-actual-return-values-and-fallbacks
description: When documenting function contracts and parameters, accurately describe return types and absent/sentinel states (nullopt, nullptr, empty containers) instead of vague 'if any' or calling optionals null
rubric: readability
severity: should_fix
---

**Rule.** Ensure docstrings, header comments, and function documentation
explicitly and accurately describe actual types, parameters, and
absent/fallback/sentinel states:
1. Refer to `std::nullopt` (or having a value / engaged / non-nullopt) for `std::optional`, reserving `nullptr` and `null` strictly for pointer nullness.
2. Distinguish between returning `std::nullopt` for `std::optional`, `nullptr` for pointers, boolean `false` for status flags, and empty containers/dictionaries/strings versus `None` or `null`.
3. Avoid vague phrasing like 'if any' or 'when available' for functions returning containers, optional values, or pointers; explicitly state what value is returned when data is absent or an operation yields no results (such as an empty container, `std::nullopt`, or `nullptr`).

**Why.** Inaccurate or vague comments force callers to inspect implementation
files to verify how missing results or fallback states are represented.
Referring to 'null' or 'nullptr' for std::optional confuses optional container
emptiness with pointer nullness. Mismatched type descriptions (e.g., claiming
'false' for std::nullopt or 'None' for {}) mislead callers into writing improper
checks, while vague phrases like 'if any' leave container emptiness versus
nullness ambiguous.

## Examples

Bad:

```cpp
// Returns the color palette, if any.
static DataVector<uint32_t> ConvertBuffer(...);

// Returns the first parseable character if `data_` can still be parsed, false otherwise.
std::optional<uint8_t> SkipSpacesAndComments();

// Note that even when non-null, the value may be outside the normal range of [100, 900].
std::optional<int> GetFontWeight() const;

// Returns the matching child node, if any.
std::optional<Node> FindChild(std::string_view name) const;

# Starlark / Python:
def get_reclient_properties(builder):
    """Returns reclient properties if remote execution is enabled; None otherwise."""
    if not builder.use_reclient:
        return {}
    return {"instance": builder.reclient_instance}
```

Good:

```cpp
// Returns the color palette, or an empty vector if there is no palette.
static DataVector<uint32_t> ConvertBuffer(...);

// Returns the first parseable character if `data_` can still be parsed, nullopt otherwise.
std::optional<uint8_t> SkipSpacesAndComments();

// Note that even when non-nullopt, the value may be outside the normal range of [100, 900].
std::optional<int> GetFontWeight() const;

// Returns the matching child node, or std::nullopt if not found.
std::optional<Node> FindChild(std::string_view name) const;

# Starlark / Python:
def get_reclient_properties(builder):
    """Returns reclient properties if remote execution is enabled; empty dict otherwise."""
    if not builder.use_reclient:
        return {}
    return {"instance": builder.reclient_instance}
```
