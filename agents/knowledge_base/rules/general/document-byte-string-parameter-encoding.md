---
name: pdfium/document-byte-string-parameter-encoding
description: When declaring methods or interfaces taking byte strings or character buffers for filenames or text, document the expected string encoding in comments
rubric: readability
severity: nit
---

**Rule.** Explicitly document the expected character encoding (e.g., UTF-8 on
all platforms vs. platform local codepage) in declaration comments for functions
and interface methods that accept raw byte strings (such as ByteString,
ByteStringView, const char*, or span<const char>) representing filenames, file
paths, or text.

**Why.** Byte string types do not embed encoding metadata at the type level.
When an interface assumes a specific encoding such as UTF-8 across all platforms
rather than the platform's default local codepage, undocumented contracts lead
to encoding mismatches and corrupted file paths between callers and
implementers.

## Examples

Bad:

```cpp
// Bad: Undocumented encoding expectations for filename parameter.
class FileAccessIface {
 public:
  virtual ~FileAccessIface() = default;
  virtual bool Open(ByteStringView file_name) = 0;
};
```

Good:

```cpp
// Good: Parameter encoding contract is explicitly documented.
class FileAccessIface {
 public:
  virtual ~FileAccessIface() = default;

  // Opens file; `file_name` is UTF-8 on all platforms.
  virtual bool Open(ByteStringView file_name) = 0;
};
```
