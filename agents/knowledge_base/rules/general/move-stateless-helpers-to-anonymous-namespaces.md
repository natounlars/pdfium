---
name: pdfium/move-stateless-helpers-to-anonymous-namespaces
description: Define helper functions that do not access class state in an anonymous namespace in the implementation file rather than declaring member functions in headers
rubric: design
severity: should_fix
---

**Rule.** Define helper functions that do not access class member variables,
private members, or instance state as free functions in an anonymous namespace
within the implementation file (.cc / .cpp) rather than declaring them as class
member functions in headers (.h). Keep class declarations in headers focused
strictly on methods that interact with or manage object state.

**Why.** Declaring stateless helper functions as class members pollutes class
declarations in headers, exposes internal implementation details, and increases
header coupling and recompilation churn. Moving them to an anonymous namespace
in the .cc file restricts symbol visibility to the single translation unit,
eliminates header clutter, and enforces internal linkage.

## Examples

Bad:

```cpp
// In cpdf_textpage.h:
class CPDF_TextPage {
 public:
  // ...
 private:
  bool RemoveSpaceAtLineEnd(const CPDF_TextObject* text_obj);
  ByteString GenerateFontSubsetName(ByteString base_font_name);
};

// In cpdf_textpage.cpp:
bool CPDF_TextPage::RemoveSpaceAtLineEnd(const CPDF_TextObject* text_obj) {
  return text_obj->CountItems() == 1 &&
         text_obj->GetItemInfo(0).char_code_ == 32;
}
```

Good:

```cpp
// In cpdf_textpage.h:
class CPDF_TextPage {
  // Stateless helpers omitted from class declaration.
};

// In cpdf_textpage.cpp:
namespace {

bool RemoveSpaceAtLineEnd(const CPDF_TextObject* text_obj) {
  return text_obj->CountItems() == 1 &&
         text_obj->GetItemInfo(0).char_code_ == 32;
}

ByteString GenerateFontSubsetName(ByteString base_font_name) {
  // ...
}

}  // namespace
```
