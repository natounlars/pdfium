---
name: pdfium/core/document-format-requirements-for-conditional-dictionary-entr
description: When conditionally populating or omitting PDF dictionary entries across format subtypes, document format-specific specification requirements in comments
rubric: readability
severity: nit
---

**Rule.** When populating PDF dictionaries or stream descriptors conditionally
across format subtypes (such as OpenType vs. TrueType or Type 1 fonts), document
format-specific specification requirements in code comments. Explicitly clarify
which formats require or forbid the entry so that intentional key omissions
across branches are obvious to reviewers and maintainers.

**Why.** In the PDF specification (ISO 32000), certain dictionary entries (such
as /Length1 in font stream dictionaries or /FontFile2 vs /FontFile3 in font
descriptors) are mandatory for some format subtypes but omitted or forbidden for
others. Leaving omissions undocumented across format branches creates ambiguity
about whether an entry was accidentally forgotten or intentionally excluded per
specification rules.

## Examples

Bad:

```cpp
if (is_opentype_cff) {
  subsetted_font_dict->SetNewFor<CPDF_Name>("Subtype", "OpenType");
} else {
  // TrueType fonts require a Length1 entry.
  subsetted_font_dict->SetNewFor<CPDF_Number>(
      "Length1", static_cast<int>(subsetted_font_data.size()));
}
```

Good:

```cpp
if (is_opentype_cff) {
  subsetted_font_dict->SetNewFor<CPDF_Name>("Subtype", "OpenType");
} else {
  // Only Type 1 and TrueType fonts require a Length1 entry.
  subsetted_font_dict->SetNewFor<CPDF_Number>(
      "Length1", static_cast<int>(subsetted_font_data.size()));
}
```
