---
name: pdfium/pass-generic-template-parameters-by-const-reference
description: When declaring functions, templates, factory methods, or constructors with non-primitive, string, struct, or generic parameters, pass read-only arguments by const reference
rubric: safety
severity: should_fix
---

**Rule.** Pass non-primitive, composite, or multi-field structs (such as `struct
tm`, `CFX_Matrix`, `CFX_FloatRect`, or geometry aggregates), string types (such
as `std::u16string` or `ByteString`), and generic template input arguments (`T`)
by `const` reference (`const T&`, `const std::u16string&`, `const tm&`) rather
than by value (`T`). In intermediate factory methods and delegating
constructors, forward non-primitive parameters by `const` reference rather than
chaining pass-by-value across layers. Maintain signature consistency across all
input parameters of the same type instead of mixing pass-by-value and
pass-by-reference.

**Why.** Passing composite, multi-field structs, strings, and generic template
parameters by value copies all underlying fields into a new stack frame on every
function call. Using `const T&` avoids unnecessary memory copying, eliminates
redundant move operations across forwarding layers, prevents unintended
conversions or object slicing, and clearly communicates to callers that the
argument is a non-mutated input.

## Examples

Bad:

```cpp
// Variant 1: Chaining pass-by-value across factory and constructor delegation
static std::unique_ptr<CFX_BidiResolver> Create(std::u16string utf16_text,
                                                ParagraphDirection direction);
CFX_BidiResolver(std::u16string utf16_text, ParagraphDirection direction);

// Variant 2: Passing multi-field structs or composite types by value
ByteString FormatPDFDate(time_t current_time, tm local_time);
void VerifyMatrix(const CFX_Matrix& matrix, CFX_Matrix result);
void ApplyTransform(const CFX_Matrix& parent, CFX_FloatRect rect);

// Variant 3: Passing generic template inputs by value
template <typename T, typename U>
size_t Fx2DSizeOrDie(T w, U h) {
  FX_SAFE_SIZE_T safe_size = w;
  safe_size *= h;
  return safe_size.ValueOrDie();
}
```

Good:

```cpp
// Variant 1: Pass by const reference across factory and constructor layers
static std::unique_ptr<CFX_BidiResolver> Create(
    const std::u16string& utf16_text,
    ParagraphDirection direction);
CFX_BidiResolver(const std::u16string& utf16_text,
                 ParagraphDirection direction);

// Variant 2: Pass structs and composite types by const reference
ByteString FormatPDFDate(time_t current_time, const tm& local_time);
void VerifyMatrixExact(const CFX_Matrix& expected, const CFX_Matrix& actual);
void ApplyTransform(const CFX_Matrix& parent, const CFX_FloatRect& rect);

// Variant 3: Pass generic template inputs by const reference
template <typename T, typename U>
size_t Fx2DSizeOrDie(const T& w, const U& h) {
  FX_SAFE_SIZE_T safe_size = w;
  safe_size *= h;
  return safe_size.ValueOrDie();
}
```
