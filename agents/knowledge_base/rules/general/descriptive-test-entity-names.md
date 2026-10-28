---
name: pdfium/descriptive-test-entity-names
description: When defining or querying test entities like bookmarks, form fields, or destinations, use descriptive names indicating the tested scenario rather than arbitrary placeholder strings
rubric: readability
severity: nit
---

**Rule.** When defining, looking up, or asserting on test entities and fixture
data (such as bookmarks, form fields, named destinations, or metadata entries),
give them descriptive, self-documenting names that reflect the specific
scenario, attribute, or edge case being tested. Avoid arbitrary placeholder
strings (such as generic titles or dummy names) that require separate inline
comments to explain what each test item represents.

**Why.** Self-documenting test item names clarify the exact scenario or
invariant under test directly in code and assertion failure messages, improving
readability and diagnostic clarity without relying on auxiliary comments.

## Examples

Bad:

```cpp
// Bad: Arbitrary bookmark title relies on a comment to explain the test scenario.
ScopedFPDFWideString title = GetFPDFWideString(L"A Good Beginning");
FPDF_BOOKMARK bookmark = FPDFBookmark_Find(document(), title.get());
ASSERT_TRUE(bookmark);
EXPECT_FALSE(FPDFBookmark_GetColor(bookmark, &red, &green, &blue));
// Should be unchanged as /C doesn't exist.
```

Good:

```cpp
// Good: Self-documenting bookmark title conveys the tested scenario directly.
ScopedFPDFWideString title = GetFPDFWideString(L"No Color Array");
FPDF_BOOKMARK bookmark = FPDFBookmark_Find(document(), title.get());
ASSERT_TRUE(bookmark);
EXPECT_FALSE(FPDFBookmark_GetColor(bookmark, &red, &green, &blue));
```
