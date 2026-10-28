---
name: pdfium/document-helper-contracts-in-headers-not-call-sites
description: When documenting helper and utility function contracts, formatting, or behavior, place specifications in header declarations and keep call-site comments focused on intent
rubric: readability
severity: nit
---

**Rule.** Document helper and utility function contracts, formatting rules, and
behavioral guarantees in the header declaration where the helper is declared,
rather than explaining them at call sites. Keep call-site comments focused on
the local intent or rationale for selecting that helper.

**Why.** Centralizing function specifications in header declarations provides a
single source of truth for all callers and prevents redundant, vague, or
out-of-sync documentation scattered across call sites.

## Examples

Bad:

```cpp
// Write float numbers differently than the `GetString()` representation.
// The leading zeroes will be omitted, and the exact value of the float will
// be written (with precision error if applicable).
return archive->WriteString(FloatToString(GetNumber()).AsStringView());
```

Good:

```cpp
// In header (stream_write_utils.h):
// Writes `value` to `stream` as a decimal string in a form suitable for PDF
// content streams. Does not use scientific notation. Omits leading zeroes.
std::ostream& WriteFloat(std::ostream& stream, float value);

// At call site (cpdf_number.cpp):
// For floats, because this is writing to file, use WriteFloat() instead of
// GetString().
return archive->WriteString(FloatToString(GetNumber()).AsStringView());
```
