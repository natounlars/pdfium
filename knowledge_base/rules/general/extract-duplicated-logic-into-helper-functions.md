---
name: pdfium/extract-duplicated-logic-into-helper-functions
description: When identical multi-line logic or validation checks are duplicated across multiple functions or overloads, extract the common code into a shared helper function.
rubric: design
severity: should_fix
---

**Rule.** Extract identical multi-line logic, validation checks, or calculations
duplicated across multiple functions or method overloads into a shared helper
function. Avoid copying non-trivial blocks of code across sibling methods or
overload variants.

**Why.** Duplicating non-trivial logic across functions creates maintenance
overhead and increases the risk of subtle divergence or bugs when subsequent
modifications or fixes are only applied to one copy.

## Examples

Bad:

```cpp
void TextPage::ProcessTextObject(TextObject* text_obj) {
  if (text_obj->CountItems() == 1) {
    TextItem item = text_obj->GetItemInfo(0);
    if (item.char_code == 32 && fabs(text_obj->GetWidth()) < kEpsilon) {
      return;
    }
  }
  // ...
}

void TextPage::ProcessTextObject(const TransformedTextObject& obj) {
  TextObject* text_obj = obj.text_obj();
  if (text_obj->CountItems() == 1) {
    TextItem item = text_obj->GetItemInfo(0);
    if (item.char_code == 32 && fabs(text_obj->GetWidth()) < kEpsilon) {
      return;
    }
  }
  // ...
}
```

Good:

```cpp
bool TextPage::ShouldSkipLineEndSpace(const TextObject* text_obj) {
  if (text_obj->CountItems() == 1) {
    TextItem item = text_obj->GetItemInfo(0);
    if (item.char_code == 32 && fabs(text_obj->GetWidth()) < kEpsilon) {
      return true;
    }
  }
  return false;
}

void TextPage::ProcessTextObject(TextObject* text_obj) {
  if (ShouldSkipLineEndSpace(text_obj)) {
    return;
  }
  // ...
}

void TextPage::ProcessTextObject(const TransformedTextObject& obj) {
  if (ShouldSkipLineEndSpace(obj.text_obj())) {
    return;
  }
  // ...
}
```
