---
name: pdfium/use-auto-with-make-retain-and-smart-pointers
description: When initializing local RetainPtr or smart pointer variables from pdfium::MakeRetain, pdfium::WrapRetain, or std::make_unique, declare them with auto instead of explicitly spelling the pointer type
rubric: readability
severity: nit
---

**Rule.** When declaring a local variable initialized from explicit smart
pointer or retain pointer factory and wrapper functions—such as
pdfium::MakeRetain<T>(), pdfium::WrapRetain(), or std::make_unique<T>()—use auto
instead of repeating the explicit pointer type (e.g. RetainPtr<T> or
std::unique_ptr<T>).

**Why.** Factory and wrapper functions like MakeRetain<T>(), WrapRetain(), and
std::make_unique<T>() already make the deduced pointer and underlying object
types obvious in the initializer expression. Spelling out the full RetainPtr<T>
or std::unique_ptr<T> type adds redundant verbosity without improving
readability.

## Examples

Bad:

```cpp
RetainPtr<StringData> pNewData =
    pdfium::WrapRetain(StringData::Create(nNewLength));
RetainPtr<CFX_DIBitmap> pBitmap = pdfium::MakeRetain<CFX_DIBitmap>();
```

Good:

```cpp
auto pNewData = pdfium::WrapRetain(StringData::Create(nNewLength));
auto pBitmap = pdfium::MakeRetain<CFX_DIBitmap>();
```
