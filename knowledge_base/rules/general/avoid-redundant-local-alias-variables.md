---
name: pdfium/avoid-redundant-local-alias-variables
description: Avoid redundant single-use intermediate local variables or aliases when passing arguments, returning values, evaluating conditions, inserting into containers, or constructing objects
rubric: readability
severity: blocking
---

**Rule.** Do not declare or retain redundant single-use intermediate local
variables, unnecessary mutable local variables, or aliases when an expression,
method call, struct field access, or object construction can be passed,
evaluated, returned, or consumed directly. Specifically:
1. **Direct call arguments, container insertions, and assertions**: Pass temporary expressions, helper return values, literals, empty braced initializers (`{}` for empty containers or spans), or direct constructions (such as `pdfium::MakeRetain<T>()` or `std::make_unique<T>()`) directly at call sites, container insertions (`push_back()`, `insert()`, `map[k] = ...`), and test assertions (e.g., `EXPECT_THAT`, `EXPECT_EQ`, `ASSERT_EQ`) instead of storing them in single-use variables.
2. **Span views and slices**: Construct span slices and temporary views inline (`pdfium::span()`, `pdfium::make_span()`, `.first()`, `.subspan()`) rather than declaring single-use intermediate span variables.
3. **No parameter or variable aliasing**: Do not declare local variables that merely alias function parameters or existing local variables without transformation.
4. **Direct returns, method chaining, and aggregate initializers**: Return expressions, struct field accesses (e.g., `return Func().member;`), chained accessors (e.g., `obj->GetDict()->GetNameFor(...)`), or constructed aggregate pairs/tuples directly (e.g., `return {StartDIBits(...), nullptr};`), avoiding redundant temporary variables and unnecessary `return std::move(var)` on by-value returns.
5. **Direct condition, switch, and ternary evaluation**: Inline simple accessors (e.g., `GetPitch()`, `.Front()`), predicates, and function calls directly into `if`/`while` conditions (e.g., `if (!ConvertBuffer(...))`), `switch` expressions, or ternary expressions rather than storing them in single-use status/result variables (such as `ret`, `res`, `result`, `success`, `ok`, `status`).

Retain an explicit named variable only when the value is reused across multiple statements, when lifetime extension is required, or when an intermediate name provides essential documentation for complex, non-obvious logic or disambiguates types.

**Why.** Redundant single-use intermediate variables, parameter aliases, and
unnecessary mutable locals clutter function scopes, obscure data flow, introduce
mutable state boilerplate, and add superfluous `std::move` indirection. They can
also incur unnecessary reference-counting operations or copies for smart
pointers and non-trivial types. Passing, evaluating, inserting, or returning
expressions directly keeps call sites, early-exit checks, container insertions,
and return statements concise, idiomatic, and readable without performance cost.

## Examples

Bad:

```cpp
// 1. Single-use locals for call arguments, container insertions, or assertions:
std::vector<uint32_t> new_obj_nums;
EXPECT_THAT(subsetter.GenerateObjectOverrides(new_obj_nums), IsEmpty());
auto subsetted_stream = pdfium::MakeRetain<CPDF_Stream>(
    std::move(font_data), std::move(font_dict));
overrides[obj_num] = subsetted_stream;
int form_obj_count = FPDFFormObj_CountObjects(form_obj);
ASSERT_EQ(kExpectedCount, form_obj_count);

// 2. Redundant parameter alias or single-use span slice:
void CPDF_InteractiveForm::AddTerminalField(
    RetainPtr<CPDF_Dictionary> pFieldDict) {
  RetainPtr<CPDF_Dictionary> pDict = pFieldDict;
  const CPDF_Object* pTObj = pDict->GetObjectFor(pdfium::form_fields::kT);
}
pdfium::span<uint8_t> buf_span = pdfium::make_span(line_buf_);
dest_buf_.AppendSpan(buf_span.first(dest_bitpos_ / 8));

// 3. Single-use temporary before return or field access:
RetainPtr<CFX_Face> face = CFX_Face::OpenFromStream(library, stream, index);
return face;
DataAndBytesConsumed result = FlateOrLZWDecode(true, src, param, 0);
return result.bytes_consumed;

// 4. Single-use variables for condition, ternary, or accessor:
bool ret = ConvertBuffer(dest_format, dest_buf_span, dest_pitch, width, height);
if (!ret)
  return false;
RetainPtr<const CPDF_Dictionary> stream_dict = file_stream->GetDict();
ByteString subtype = stream_dict->GetNameFor("Subtype");
```

Good:

```cpp
// 1. Pass inline initializers, construct in-place, and assert directly:
EXPECT_THAT(subsetter.GenerateObjectOverrides({}), IsEmpty());
overrides[obj_num] = pdfium::MakeRetain<CPDF_Stream>(
    std::move(font_data), std::move(font_dict));
ASSERT_EQ(kExpectedCount, FPDFFormObj_CountObjects(form_obj));

// 2. Use parameter directly and construct span slice inline:
void CPDF_InteractiveForm::AddTerminalField(
    RetainPtr<CPDF_Dictionary> pFieldDict) {
  const CPDF_Object* pTObj =
      pFieldDict->GetObjectFor(pdfium::form_fields::kT);
}
dest_buf_.AppendSpan(pdfium::span(line_buf_).first(dest_bitpos_ / 8));

// 3. Return expression or struct field directly:
return CFX_Face::OpenFromStream(library, stream, index);
return FlateOrLZWDecode(true, src, param, 0).bytes_consumed;

// 4. Inline function call in condition and chain accessors:
if (!ConvertBuffer(dest_format, dest_buf_span, dest_pitch, width, height))
  return false;
ByteString subtype = file_stream->GetDict()->GetNameFor("Subtype");
```
