---
name: pdfium/xfa/use-clear-on-cppgc-member-handles
description: When resetting or clearing a cppgc::Member or cppgc::WeakMember handle, call .Clear() instead of assigning nullptr
rubric: readability
severity: nit
---

**Rule.** Prefer calling .Clear() to reset or null out a cppgc::Member or
cppgc::WeakMember handle rather than assigning nullptr.

**Why.** Calling the .Clear() member method explicitly clears the
garbage-collected member handle and adheres to the project's cppgc subsystem
conventions.

## Examples

Bad:

```cpp
// Assigning nullptr directly to cppgc::Member
loader_ = nullptr;
```

Good:

```cpp
// Explicitly calling Clear() on cppgc::Member
loader_.Clear();
```
