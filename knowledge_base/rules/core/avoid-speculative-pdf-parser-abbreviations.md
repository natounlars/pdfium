---
name: pdfium/core/avoid-speculative-pdf-parser-abbreviations
description: When updating PDF parser mappings or abbreviation tables, do not add speculative or non-standard abbreviations and aliases without official specification backing
rubric: correctness
severity: should_fix
---

**Rule.** Do not introduce speculative or non-standard abbreviations, aliases,
or syntax extensions in PDF parser lookup tables without backing from an
official ISO 32000 standard or published extension specification. Ensure all
parser keyword, key, and filter abbreviation mappings strictly correspond to
standardized PDF specification entries.

**Why.** Adding unstandardized abbreviations or aliases causes PDFium to accept
non-conforming PDF documents that fail in other standard PDF viewers, and risks
syntax collisions with future official PDF specification revisions.

## Examples

Bad:

```cpp
// Non-standard speculative abbreviation added to inline filter table
const AbbrPair kInlineValueAbbr[] = {
    {"A85", "ASCII85Decode"},
    {"AHx", "ASCIIHexDecode"},
    {"BDC", "BrotliDecode"},
    {"DCT", "DCTDecode"},
};
```

Good:

```cpp
// Only standardized ISO 32000 inline filter abbreviations included
const AbbrPair kInlineValueAbbr[] = {
    {"A85", "ASCII85Decode"},
    {"AHx", "ASCIIHexDecode"},
    {"DCT", "DCTDecode"},
};
```
