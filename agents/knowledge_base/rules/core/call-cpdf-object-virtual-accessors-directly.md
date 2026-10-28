---
name: pdfium/core/call-cpdf-object-virtual-accessors-directly
description: When retrieving strings, text, or numbers from a CPDF_Object, call virtual accessors like GetUnicodeText() directly instead of downcasting via ToString() or AsString()
rubric: readability
severity: nit
---

**Rule.** When reading values from a CPDF_Object, invoke virtual base-class
accessors (such as GetUnicodeText(), GetString(), GetNumber(), or GetInteger())
directly on the object. Do not downcast to concrete subclasses (such as
CPDF_String or CPDF_Number) using helpers like ToString(), ToNumber(),
AsString(), or AsNumber() solely to call these accessors.

**Why.** CPDF_Object declares virtual accessor methods with safe default
implementations on the base class that concrete subclasses override. Downcasting
to concrete types solely to call these methods introduces unnecessary casts,
intermediate variables, and boilerplate code.

## Examples

Bad:

```cpp
RetainPtr<const CPDF_String> string_object = ToString(object);
return Utf16EncodeMaybeCopyAndReturnLength(string_object->GetUnicodeText(),
                                           buffer_span);
```

Good:

```cpp
return Utf16EncodeMaybeCopyAndReturnLength(object->GetUnicodeText(),
                                           buffer_span);
```
