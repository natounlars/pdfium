---
name: pdfium/core/prefer-retainptr-constructor-for-cpdf-object-subtype
description: When acquiring, cloning, or downcasting ref-counted objects like CPDF_Object subtypes, initialize typed RetainPtr directly instead of holding raw pointers or calling WrapRetain
rubric: safety
severity: should_fix
---

**Rule.** When acquiring, casting, cloning, or downcasting a reference-counted
object or `CPDF_Object` to a specific subtype (such as `CPDF_Dictionary`,
`CPDF_Array`, or `CPDF_Stream`) that will be retained or passed to functions
expecting `RetainPtr<T>`, initialize the local variable as a typed
`RetainPtr<Subtype>` immediately at acquisition. Use `To<Type>()` helper
overloads (e.g., `ToDictionary(obj->Clone())`) or direct `RetainPtr<const
Subtype>` constructors (e.g., `RetainPtr<const CPDF_Stream>(obj->AsStream())`).
Avoid holding an unrooted raw pointer locally and calling `pdfium::WrapRetain()`
downstream, and avoid storing an untyped `RetainPtr<CPDF_Object>` alongside a
separate raw pointer obtained from `AsMutable<Type>()`.

**Why.** Holding an unrooted raw pointer to a reference-counted object leaves
its lifetime unprotected across intermediate statements, creating potential
use-after-free hazards if the underlying object is released before consumption.
Storing untyped `RetainPtr<CPDF_Object>` alongside raw subtype pointers adds
unnecessary variable boilerplate. Initializing a typed `RetainPtr<Subtype>`
upfront establishes explicit reference ownership in the local scope, guarantees
the object remains rooted, allows clean ownership transfer via `std::move()`,
and eliminates verbose inline `pdfium::WrapRetain()` calls.

## Examples

Bad:

```cpp
// Bad: Holding raw pointer and calling WrapRetain() inline downstream
const CPDF_Stream* p = pObj->AsStream();
if (!p)
  return false;
buf << p->GetDict() << "stream\r\n";
auto pAcc = pdfium::MakeRetain<CPDF_StreamAcc>(pdfium::WrapRetain(p));

// Bad: Storing untyped RetainPtr alongside separate raw pointer
RetainPtr<CPDF_Object> new_root = candidate.root_font->Clone();
CPDF_Dictionary* mutable_root = new_root->AsMutableDictionary();
mutable_root->SetNewFor<CPDF_Name>("BaseFont", name);
```

Good:

```cpp
// Good: Storing in RetainPtr upfront and passing directly or with std::move()
RetainPtr<const CPDF_Stream> p(pObj->AsStream());
if (!p)
  return false;
buf << p->GetDict() << "stream\r\n";
auto pAcc = pdfium::MakeRetain<CPDF_StreamAcc>(std::move(p));

// Good: Use ToDictionary() overload taking and returning RetainPtr<T>
RetainPtr<CPDF_Dictionary> new_root = ToDictionary(candidate.root_font->Clone());
new_root->SetNewFor<CPDF_Name>("BaseFont", name);
```
