---
name: pdfium/prefer-smart-pointer-assignment-over-reset
description: When updating or reassigning smart pointers (such as RetainPtr or std::unique_ptr) from smart pointer expressions, use assignment (operator=) rather than calling Reset()
rubric: readability
severity: nit
---

**Rule.** When updating or reassigning a smart pointer (such as `RetainPtr<T>`,
`std::unique_ptr<T>`, or `scoped_refptr<T>`) from another smart pointer instance
or an expression/helper returning a smart pointer, use direct assignment (`ptr =
expr;`) rather than calling `.Reset(expr)` or `.reset(expr)`. Reserve `.Reset()`
/ `.reset()` for assigning from raw pointers (`ptr.Reset(raw_ptr);`) or clearing
the pointer (`ptr.Reset();` or `ptr = nullptr;`).

**Why.** `RetainPtr::Reset()` and smart pointer `reset()` methods take raw
pointer arguments (`T*`). Passing a smart pointer or temporary into `.Reset()`
decays or converts it to a raw pointer, bypassing move/copy assignment
semantics, obscuring ownership transfer, and causing unnecessary reference count
increments and decrements (refcount churn) for refcounted pointers. Direct
assignment (`operator=`) cleanly leverages move or copy assignment without
refcount overhead.

## Examples

Bad:

```cpp
// Bad: Passing smart pointer expressions into Reset() converts to raw pointers and causes refcount churn.
stream.Reset(doc->CreateModifiedAPStream(std::move(new_stream_dict)));
next_object_.Reset(it->Increment());
```

Good:

```cpp
// Good: Direct assignment uses move/copy assignment (operator=) without refcount churn.
stream = doc->CreateModifiedAPStream(std::move(new_stream_dict));
next_object_ = it->Increment();
```
