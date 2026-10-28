---
name: pdfium/fxjs/return-kno-for-unhandled-v8-property-interceptors
description: When implementing V8 property interceptor callbacks returning v8::Intercepted, return v8::Intercepted::kNo for unhandled properties and v8::Intercepted::kYes when handled or reporting errors
rubric: correctness
severity: should_fix
---

**Rule.** In V8 property interceptor callbacks (such as getter, setter, query,
or deleter callbacks returning `v8::Intercepted`), return `v8::Intercepted::kNo`
when the requested property is unhandled, absent, or unknown, allowing V8 to
continue prototype chain lookup; do not return `kYes` or set legacy internal
sentinel values (such as `v8::internal::ABSENT` or integer status codes on
`info.GetReturnValue()`). Additionally, return `v8::Intercepted::kYes` when the
interceptor successfully handles the property or when reporting an error or
throwing an exception to terminate property resolution.

**Why.** Returning `v8::Intercepted::kNo` signals to V8 that the interceptor did
not handle the property, prompting V8 to traverse the prototype chain or
standard property lookups without relying on legacy sentinel values on
`PropertyCallbackInfo`. Conversely, returning `v8::Intercepted::kYes` stops
property resolution; this is required both when an interceptor successfully
handles a property and when it encounters/reports an error or throws an
exception, preventing unwanted prototype fallthrough on failure.

## Examples

Bad:

```cpp
// Variant 1: Setting legacy sentinels or returning kYes when unhandled
v8::Intercepted NamedPropertyQueryCallback(
    v8::Local<v8::Name> property,
    const v8::PropertyCallbackInfo<v8::Integer>& info) {
  if (DynPropQueryAdapter(info.GetIsolate(), pClass, info.Holder(), szProp)) {
    info.GetReturnValue().Set(v8::DontDelete);
    return v8::Intercepted::kYes;
  }
  const int32_t iV8Absent = 64;
  info.GetReturnValue().Set(iV8Absent);
  return v8::Intercepted::kYes;
}

// Variant 2: Returning kNo after reporting an error
if (result.HasError()) {
  pRuntime->Error(
      JSFormatErrorString("global", "GetProperty", result.Error()));
  return v8::Intercepted::kNo;
}
```

Good:

```cpp
// Variant 1: Return kNo when unhandled so V8 continues prototype lookup
v8::Intercepted NamedPropertyQueryCallback(
    v8::Local<v8::Name> property,
    const v8::PropertyCallbackInfo<v8::Integer>& info) {
  if (DynPropQueryAdapter(info.GetIsolate(), pClass, info.Holder(), szProp)) {
    info.GetReturnValue().Set(v8::DontDelete);
    return v8::Intercepted::kYes;
  }
  return v8::Intercepted::kNo;
}

// Variant 2: Return kYes when error occurred to stop resolution
if (result.HasError()) {
  pRuntime->Error(
      JSFormatErrorString("global", "GetProperty", result.Error()));
  return v8::Intercepted::kYes;
}
```
