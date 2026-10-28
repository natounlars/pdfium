---
name: pdfium/initialize-fallible-member-into-local-raii-variable
description: When performing multi-step or fallible initialization of a member resource, initialize into a local RAII variable and move into the member only upon success
rubric: readability
severity: should_fix
---

**Rule.** When performing multi-step or fallible initialization of a member
resource, initialize and configure the resource in a local RAII handle (such as
`std::unique_ptr` or a scoped wrapper) and move it into the member variable only
after all initialization steps succeed. Do not assign the resource to the member
variable incrementally across intermediate steps that can fail.

**Why.** Assigning to a member variable before all initialization steps complete
risks leaving the containing object in a partially initialized or invalid state
if an intermediate step fails. Using a local RAII handle ensures that any early
return or error bailout automatically tears down the intermediate resource
without manual cleanup.

## Examples

Bad:

```cpp
paragraph_bidi_.reset(
    ubidi_openSized(static_cast<int32_t>(text.GetLength()), 0, &status));
if (U_FAILURE(status)) {
  paragraph_bidi_.reset();
  return;
}
ubidi_setPara(paragraph_bidi_.get(), text.c_str(), -1, nullptr, &status);
if (U_FAILURE(status)) {
  paragraph_bidi_.reset();
  return;
}
```

Good:

```cpp
ScopedUBiDi local_bidi(
    ubidi_openSized(static_cast<int32_t>(text.GetLength()), 0, &status));
if (U_FAILURE(status)) {
  return;
}
ubidi_setPara(local_bidi.get(), text.c_str(), -1, nullptr, &status);
if (U_FAILURE(status)) {
  return;
}
paragraph_bidi_ = std::move(local_bidi);
```
