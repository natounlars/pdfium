---
name: pdfium/avoid-tautological-token-checks-in-serialization-tests
description: When asserting on serialized PDF output in tests, avoid tautological substring checks on ubiquitous tokens like 'endobj'; assert specific object IDs or count incremental markers
rubric: testing
severity: should_fix
---

**Rule.** When testing PDF serialization, document modification, or incremental
saving in unit and embedder tests, do not assert the bare presence of ubiquitous
PDF tokens (such as "endobj", "xref", or "trailer") using simple substring
matches like HasSubstr(). Instead, verify specific new or modified object
identifiers (e.g. "35 0 obj"), assert the exact frequency of incremental markers
(e.g. counting occurrences of "trailer" or "/Prev"), or parse and inspect the
saved document objects directly.

**Why.** Tokens like "endobj", "xref", and "trailer" exist in virtually every
valid PDF document. Asserting only their presence passes vacuously against the
original document content even if the save logic fails to write any new or
modified objects. Verifying exact occurrence counts, specific object numbers, or
parsed structures ensures tests accurately detect serialization and incremental
save failures.

## Examples

Bad:

```cpp
// Tautological check: "endobj" already exists in the original document.
EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_INCREMENTAL));
EXPECT_THAT(GetString(), HasSubstr("endobj"));
```

Good:

```cpp
// Verify incremental save appended new trailer and markers, or specific object ID:
EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_INCREMENTAL));
std::string saved_content = GetString();
EXPECT_EQ(2u, count_occurrences(saved_content, "trailer"));
EXPECT_EQ(1u, count_occurrences(saved_content, "/Prev"));
EXPECT_THAT(saved_content, HasSubstr("35 0 obj"));
```
