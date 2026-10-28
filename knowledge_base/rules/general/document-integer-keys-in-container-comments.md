---
name: pdfium/document-integer-keys-in-container-comments
description: When documenting associative containers or maps keyed by primitive integer types, explicitly describe what the key represents rather than referring vaguely to the entity
rubric: readability
severity: nit
---

**Rule.** When documenting associative containers, data tables, or type aliases
keyed by primitive integer types (such as std::map<uint32_t, T>), explicitly
specify what the integer key represents (such as PDF object numbers, character
codes, glyph indices, or byte offsets). Do not refer vaguely to the underlying
conceptual entity without identifying the specific numerical representation used
for keys.

**Why.** Primitive integer types like uint32_t or size_t can represent many
distinct domain concepts in PDF processing, including object numbers, character
codes, glyph IDs, or byte offsets. Stating the exact representation in comments
prevents ambiguity, avoids confusing different indexing schemes, and ensures
callers supply the correct key domain values.

## Examples

Bad:

```cpp
// Mapping from font file streams to subset candidates.
std::map<uint32_t, CPDF_FontSubsetter::SubsetCandidate> candidates_;
```

Good:

```cpp
// Map of font file stream object numbers to subset candidates.
std::map<uint32_t, CPDF_FontSubsetter::SubsetCandidate> candidates_;
```
