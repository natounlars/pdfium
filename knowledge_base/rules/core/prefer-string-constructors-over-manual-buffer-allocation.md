---
name: pdfium/core/prefer-string-constructors-over-manual-buffer-allocation
description: When returning or constructing string instances (such as ByteString or WideString), prefer public constructors over manually allocating internal StringData buffers
rubric: readability
severity: nit
---

**Rule.** When creating or returning new string instances (such as ByteString or
WideString), prefer using existing constructors (such as ByteString(ptr, size)
or ByteString(span)) rather than manually allocating internal backing data
structures (such as StringData::Create()) and assigning them to private member
fields.

**Why.** Reusing public constructors delegates buffer management and retention
to established, tested construction paths, reducing coupling to internal buffer
implementation details and avoiding boilerplate.

## Examples

Bad:

```cpp
auto copy_span = m_pData->span().subspan(first, count);
RetainPtr<StringData> pNewData = pdfium::WrapRetain(
    StringData::Create(copy_span.data(), copy_span.size()));

ByteString dest;
dest.m_pData = std::move(pNewData);
return dest;
```

Good:

```cpp
auto copy_span = m_pData->span().subspan(first, count);
return ByteString(copy_span.data(), copy_span.size());
```
