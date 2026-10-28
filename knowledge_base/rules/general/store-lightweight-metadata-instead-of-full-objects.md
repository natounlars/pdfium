---
name: pdfium/store-lightweight-metadata-instead-of-full-objects
description: When storing or caching metadata like dimensions or counts from resource objects, store scalar values directly instead of retaining full ref-counted objects
rubric: safety
severity: should_fix
---

**Rule.** Store only the required scalar attributes, dimensions, or lightweight
structs (such as CFX_Size, CFX_PointF, or size_t) rather than holding full
resource objects or smart pointers (such as RetainPtr<CPDF_Image> or
RetainPtr<CPDF_Stream>) when only metadata is queried. Avoid storing or exposing
getters and setters for full resource objects when downstream callers only
inspect scalar properties.

**Why.** Retaining full resource objects or ref-counted smart pointers keeps
underlying large buffers, streams, or document graphs alive longer than
necessary, wastes memory, and adds unnecessary reference counting and copying
overhead.

## Examples

Bad:

```cpp
class CPDF_ImageObject {
 public:
  void SetMask(RetainPtr<CPDF_Image> pMask);
  RetainPtr<CPDF_Image> GetMask() const;
 private:
  RetainPtr<CPDF_Image> m_pMask;
};
```

Good:

```cpp
class CPDF_ImageObject {
 public:
  void SetMaskSize(const CFX_Size& mask_size);
  CFX_Size GetMaskSize() const;
 private:
  CFX_Size m_ImageMaskSize;
};
```
