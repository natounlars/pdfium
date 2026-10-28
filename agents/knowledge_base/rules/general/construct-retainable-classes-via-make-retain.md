---
name: pdfium/construct-retainable-classes-via-make-retain
description: When defining or instantiating Retainable classes, enforce heap allocation via pdfium::MakeRetain using CONSTRUCT_VIA_MAKE_RETAIN with private or protected constructors
rubric: safety
severity: should_fix
---

**Rule.** Classes inheriting from Retainable must enforce heap-only allocation
by declaring CONSTRUCT_VIA_MAKE_RETAIN and making their constructors and
destructors private (or protected for non-final base classes). Callers and unit
tests must instantiate Retainable objects exclusively via
pdfium::MakeRetain<T>() rather than allocating them directly on the stack or via
bare new.

**Why.** Retainable uses intrusive reference counting where releasing the last
RetainPtr invokes delete this. Stack-allocating a Retainable object or exposing
public constructors creates severe memory safety hazards, including illegal
delete on stack memory and use-after-free bugs if a RetainPtr outlives the stack
scope.

## Examples

Bad:

```cpp
// In header:
class CPDF_FormField : public Retainable {
 public:
  CPDF_FormField(CPDF_InteractiveForm* pForm, RetainPtr<CPDF_Dictionary> dict);
  ~CPDF_FormField() override;
};

// In caller or unit test:
CPDF_FormField form_field(&form, std::move(form_dict));
```

Good:

```cpp
// In header:
class CPDF_FormField final : public Retainable {
 public:
  CONSTRUCT_VIA_MAKE_RETAIN;
  // ...
 private:
  CPDF_FormField(CPDF_InteractiveForm* pForm, RetainPtr<CPDF_Dictionary> dict);
  ~CPDF_FormField() override;
};

// In caller or unit test:
auto form_field =
    pdfium::MakeRetain<CPDF_FormField>(&form, std::move(form_dict));
```
