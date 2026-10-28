---
name: pdfium/place-block-comments-on-own-line
description: When writing explanatory comments for a block or conditional branch, place the comment on its own line rather than trailing after an opening brace
rubric: readability
severity: nit
---

**Rule.** When adding an explanatory comment for a control-flow branch or code
block (such as an `if`, `else`, `for`, `while`, or `switch` block), place the
comment on its own dedicated line inside or immediately preceding the block. Do
not append trailing comments to lines containing opening braces or control-flow
statements like `} else {`.

**Why.** Trailing comments on control-flow opening brace lines clutter branch
headers, make comments harder to scan, and disrupt standard code formatting.
Placing comments on their own line inside or before the block clearly associates
the explanation with the block's body.

## Examples

Bad:

```cpp
if (word == pdfium::ascii::kReturn) {
  InsertReturn();
} else {  // Not a special character, just typing letters.
  InsertWord(word, charset);
}
```

Good:

```cpp
if (word == pdfium::ascii::kReturn) {
  InsertReturn();
} else {
  // Not a special character, just typing letters.
  InsertWord(word, charset);
}
```
