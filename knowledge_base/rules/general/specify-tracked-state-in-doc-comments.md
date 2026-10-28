---
name: pdfium/specify-tracked-state-in-doc-comments
description: When documenting function side effects or internal tracking in comments, specify the exact identifier or state recorded rather than vague phrases like 'keeps track of'
rubric: readability
severity: nit
---

**Rule.** When documenting function side effects, caching, or internal state
tracking in declaration comments, explicitly name the specific identifier,
property, or state recorded (such as an assigned object number or ID) rather
than using vague phrases like 'keeps track of'. Clarify whether the method
retains object ownership or merely records an identifier.

**Why.** Vague descriptions like 'keeps track of' leave callers uncertain about
whether a method manages object ownership, retains references, or records an
identifier, creating an ambiguous API contract.

## Examples

Bad:

```cpp
// Behaves like NewIndirect<CPDF_Stream>(dict), but keeps track of the new
// stream.
RetainPtr<CPDF_Stream> CreateModifiedAPStream(RetainPtr<CPDF_Dictionary> dict);
```

Good:

```cpp
// Behaves like NewIndirect<CPDF_Stream>(dict), but keeps track of the object
// number assigned to the newly created stream.
RetainPtr<CPDF_Stream> CreateModifiedAPStream(RetainPtr<CPDF_Dictionary> dict);
```
