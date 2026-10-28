---
name: pdfium/fpdfsdk/verify-coordinate-out-parameter-order-in-c-api-calls
description: When calling public C API coordinate accessors or aggregate-initializing FS_RECTF structs, verify coordinate ordering against header declarations (LTRB for FS_RECTF)
rubric: correctness
severity: should_fix
---

**Rule.** When calling public C API coordinate accessors or
aggregate-initializing FS_RECTF structs, verify the exact coordinate ordering
against the type or function declaration. For FS_RECTF, supply coordinates in
left, top, right, bottom ({left, top, right, bottom} / LTRB) order. Do not
assume uniform ordering across C APIs, as functions follow distinct conventions
(such as LTRB for FPDFLink_GetRect, LRBT for FPDFText_GetCharBox, and LBRT for
FPDFPageObj_GetBounds and CFX_FloatRect).

**Why.** PDFium uses inconsistent coordinate ordering across public C APIs and
coordinate structures. Aggregate-initializing FS_RECTF using LRBT/LBRT or
passing out-parameter pointers in the wrong order silently transposes top,
right, and bottom coordinates, leading to inverted bounding boxes, failing test
assertions, or logic bugs.

## Examples

Bad:

```cpp
// FS_RECTF aggregate initialization mistakenly using LRBT order:
CompareFS_RECTF({4.0f, 3.0f, 2.0f, 1.0f}, rect);

// FPDFLink_GetRect expects (left, top, right, bottom)
double left, right, top, bottom;
EXPECT_TRUE(FPDFLink_GetRect(pagelink, 0, 0, &left, &bottom, &right, &top));

// FPDFText_GetCharBox expects (left, right, bottom, top)
EXPECT_TRUE(FPDFText_GetCharBox(text_page, 0, &left, &top, &right, &bottom));
```

Good:

```cpp
// FS_RECTF initialized with {left, top, right, bottom} (LTRB):
CompareFS_RECTF({4.0f, 1.0f, 3.0f, 2.0f}, rect);

// FPDFLink_GetRect expects (left, top, right, bottom)
double left, top, right, bottom;
EXPECT_TRUE(FPDFLink_GetRect(pagelink, 0, 0, &left, &top, &right, &bottom));

// FPDFText_GetCharBox expects (left, right, bottom, top)
double char_left, char_right, char_bottom, char_top;
EXPECT_TRUE(FPDFText_GetCharBox(text_page, 0, &char_left, &char_right, &char_bottom, &char_top));
```
