---
name: pdfium/avoid-explicit-string-constructors-for-literals
description: When passing string literals to functions taking ByteString, WideString, or their string views, pass literals directly without explicit constructor calls
rubric: readability
severity: should_fix
---

**Rule.** Do not explicitly construct ByteString, ByteStringView, WideString, or
WideStringView temporary objects when passing string literals to functions that
accept these types or const references to them. Pass string literals directly to
rely on implicit conversion.

**Why.** PDFium's string and view classes (ByteString, WideString,
ByteStringView, and WideStringView) provide implicit constructors from C-style
string pointers (const char* and const wchar_t*). Explicitly wrapping string
literals in temporary constructor calls adds unnecessary boilerplate and visual
clutter without providing any benefit.

## Examples

Bad:

```cpp
file_spec_dict->SetNewFor<CPDF_String>(ByteString("Desc"), byte_string_value);
dict->SetFor(ByteString("Type"), pdfium::MakeRetain<CPDF_Name>("Annot"));
HandleLookup(WideStringView(L"DefaultValue"));
```

Good:

```cpp
file_spec_dict->SetNewFor<CPDF_String>("Desc", byte_string_value);
dict->SetFor("Type", pdfium::MakeRetain<CPDF_Name>("Annot"));
HandleLookup(L"DefaultValue");
```
