---
name: pdfium/no-unused-methods-on-scoper-classes
description: When implementing custom RAII scoper or helper utility classes, keep member interfaces minimal to existing callers and avoid adding speculative, uncalled methods
rubric: design
severity: nit
---

**Rule.** Do not add speculative or unused member functions (such as
`release()`, `reset()`, or extra accessors) to custom RAII scoper or helper
utility classes. Keep class interfaces minimal to what existing callers strictly
require, adding operations only when active call sites need them.

**Why.** Adding speculative or uncalled methods to internal utility and scoper
classes introduces dead code, increases maintenance and testing overhead, and
risks subtle ownership bugs without providing immediate value.

## Examples

Bad:

```cpp
class ScopedFD {
 public:
  explicit ScopedFD(int fd) : fd_(fd) {}
  ~ScopedFD() { Close(); }

  int get() const { return fd_; }
  int release();            // Speculative: no callers in codebase.
  void reset(int fd = -1);  // Speculative: no callers in codebase.

 private:
  void Close();
  int fd_ = -1;
};
```

Good:

```cpp
class ScopedFD {
 public:
  explicit ScopedFD(int fd) : fd_(fd) {}
  ~ScopedFD() { Close(); }

  int get() const { return fd_; }

 private:
  void Close();
  int fd_ = -1;
};
```
