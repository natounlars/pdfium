---
name: pdfium/use-boolean-conversion-for-pointer-null-checks
description: When checking pointers, smart pointers, or scoped handles in conditionals and assertions, rely on boolean conversion instead of comparing to nullptr, calling .get(), or using double negation (!!)
rubric: readability
severity: nit
---

**Rule.** Rely directly on contextual boolean conversion (e.g., `if (ptr)`, `if
(!ptr)`, `DCHECK(ptr)`, `ASSERT_TRUE(ptr)`, `EXPECT_TRUE(ptr)`,
`ASSERT_FALSE(ptr)`, `EXPECT_FALSE(ptr)`) when checking raw pointers, smart
pointers (`cppgc::Member`, `RetainPtr`, `std::unique_ptr`, `UnownedPtr`), scoped
handle wrappers (`ScopedFPDF*`), or boolean-convertible objects for nullness or
validity. Do not explicitly compare against `nullptr` or `NULL` (e.g., `if (ptr
== nullptr)`, `ASSERT_NE(ptr, nullptr)`, `EXPECT_EQ(nullptr, ptr)`), call
`.get()` inside boolean checks or assertions (e.g., `if (ptr.get())`,
`ASSERT_TRUE(ptr.get())`), or use redundant double negation (`!!ptr`) in
conditional statements or boolean expressions. Reserve `.get()` solely for
passing unwrapped raw pointers or handles to C-style API functions.

**Why.** In C++, raw pointers, smart pointers, and RAII scoped handle wrappers
provide `explicit operator bool()` and contextually convert to boolean in
conditional statements (`if`, `while`, `for`), logical operators (`&&`, `||`),
`DCHECK` macros, and GoogleTest assertions. Using direct boolean conversion is
more concise and idiomatic than explicit `nullptr`/`NULL` comparisons, redundant
`.get()` calls, or double negation (`!!`) without sacrificing diagnostics.
Reserving `.get()` strictly for C-style API boundaries keeps handle unwrapping
explicit and clear.

## Examples

Bad:

```cpp
// Redundant .get(), nullptr comparisons, or double negation (!!) in conditionals
if (dict == nullptr || font.get()) {
  return;
}
if (!!layout_item_) {
  layout_item_->RemoveChild(item);
}
DCHECK(page.get());

// Redundant .get() or nullptr comparisons in GoogleTest assertions
ASSERT_NE(extracted_bitmap, nullptr);
EXPECT_EQ(nullptr, cpdf_page->GetRenderContext());
ASSERT_TRUE(page0.get());
EXPECT_FALSE(scoped_annot.get());
```

Good:

```cpp
// Direct contextual boolean conversion in conditionals and checks
if (!dict || font) {
  return;
}
if (layout_item_) {
  layout_item_->RemoveChild(item);
}
DCHECK(page);

// Direct boolean assertions in GoogleTest
ASSERT_TRUE(extracted_bitmap);
EXPECT_FALSE(cpdf_page->GetRenderContext());
ASSERT_TRUE(page0);
EXPECT_FALSE(scoped_annot);

// .get() reserved for passing raw handles to C-style APIs
FPDF_PAGEOBJECT text_object = FPDFPage_GetObject(page0.get(), 0);
```
