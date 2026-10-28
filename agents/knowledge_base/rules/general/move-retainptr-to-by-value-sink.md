---
name: pdfium/move-retainptr-to-by-value-sink
description: When passing, forwarding, or member-initializing smart pointers on last use, use std::move; avoid const RetainPtr& sinks or moving raw pointers and scalars
rubric: safety
severity: should_fix
---

**Rule.** When passing, assigning, or inserting a ref-counted smart pointer
(such as RetainPtr<T> or scoped_refptr<T>), std::unique_ptr<T>, or movable sink
into a by-value sink parameter, constructor, factory helper (like
pdfium::MakeRetain<T>() or MakeRefCounted<T>()), container (e.g., push_back(),
emplace_back(), insert()), or struct, pass it with std::move() if the caller or
enclosing scope has no further use for the variable. When declaring functions or
constructors that take, retain, or forward ownership into member storage or
another sink, declare the parameter by value rather than const RetainPtr<T>& (or
const scoped_refptr<T>&) and initialize storage using std::move() in the
initializer list or body (: member_(std::move(param))). Additionally, do not
apply std::move() to primitive scalar values (such as bool or integer types) or
raw pointers (T*), including when assigning to or resetting smart pointers (use
.Reset(raw_ptr) or direct assignment instead); moving scalars and raw pointers
is a no-op and frequently masks argument transposition bugs or misunderstanding
of pointer types.

**Why.** Copying a ref-counted smart pointer such as RetainPtr<T> or
scoped_refptr<T> invokes its copy constructor or copy assignment operator,
incurring atomic reference count increment and decrement overhead (refcount
churn). Using std::move() transfers ownership directly with zero refcount
manipulation when the local object has reached the end of its lifetime.
Declaring sink parameters by value allows callers with rvalues to transfer
ownership without refcount modifications while allowing lvalue callers to copy
explicitly, whereas declaring sink parameters as const RetainPtr<T>& forces an
unnecessary refcount increment when storing into member variables. Conversely,
calling std::move() on primitive scalar types or raw pointers produces an rvalue
reference (T*&&) that performs a plain scalar copy without move semantics,
creates visual clutter, misleadingly implies ownership transfer, and frequently
indicates that an intended smart pointer move target was missed.

## Examples

Bad:

```cpp
// Bad: Passing on last use without std::move(); inserting into container by copy
RetainPtr<CPDF_Dictionary> dict = FetchDict();
AddForm(dict, name);
auto page = pdfium::MakeRetain<CPDF_Page>(doc, dict);

RetainPtr<CPDF_StreamAcc> stream = FetchStream();
packets.push_back({name->GetString(), stream});

// Bad: Taking const RetainPtr<T>& in sink constructor, forcing refcount increment
class FaxEncoder {
 public:
  explicit FaxEncoder(const RetainPtr<CFX_DIBBase>& src) : src_(src) {}
 private:
  RetainPtr<CFX_DIBBase> src_;
};

// Bad: Moving primitive scalar bool or raw pointer
auto driver = std::make_unique<CFX_AggDeviceDriver>(
    std::move(pBitmap), bRgbByteOrder, pBackdropBitmap,
    std::move(bGroupKnockout));

CPDF_Object* direct = holder_->GetOrParseIndirectObject(ref_obj_num);
root_ = std::move(direct);
```

Good:

```cpp
// Good: Using std::move() on last use and when inserting into containers
RetainPtr<CPDF_Dictionary> dict = FetchDict();
AddForm(std::move(dict), name);
auto page = pdfium::MakeRetain<CPDF_Page>(doc, std::move(dict));

RetainPtr<CPDF_StreamAcc> stream = FetchStream();
packets.push_back({name->GetString(), std::move(stream)});

// Good: Passing sink parameter by value and moving into member storage
class FaxEncoder {
 public:
  explicit FaxEncoder(RetainPtr<CFX_DIBBase> src) : src_(std::move(src)) {}
 private:
  RetainPtr<CFX_DIBBase> src_;
};

// Good: Moving move-capable smart pointers; passing scalar bool and raw pointers directly
auto driver = std::make_unique<CFX_AggDeviceDriver>(
    std::move(pBitmap), bRgbByteOrder, std::move(pBackdropBitmap),
    bGroupKnockout);

CPDF_Object* direct = holder_->GetOrParseIndirectObject(ref_obj_num);
root_.Reset(direct);
```
