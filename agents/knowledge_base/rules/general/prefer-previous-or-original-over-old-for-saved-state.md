---
name: pdfium/prefer-previous-or-original-over-old-for-saved-state
description: When naming variables or member fields that store prior state to be restored later, use previous_ or original_ rather than old_
rubric: readability
severity: nit
---

**Rule.** When naming variables, parameters, or member fields that store prior
state to be restored later (such as in test fixture setup/teardown or RAII
scoped guard objects), use `previous_` or `original_` rather than `old_`.
Reserve `old_` for data that is genuinely deprecated, superseded, or obsolete.

**Why.** `previous_` and `original_` clearly convey preceding or initial state
preserved for subsequent restoration, whereas `old_` is ambiguous and commonly
implies stale, deprecated, or dead data.

## Examples

Bad:

```cpp
class ScopedBrotliSetting {
 public:
  ScopedBrotliSetting() : old_brotli_(GetBrotli()) { SetBrotli(true); }
  ~ScopedBrotliSetting() { SetBrotli(old_brotli_); }

 private:
  bool old_brotli_;
};
```

Good:

```cpp
class ScopedBrotliSetting {
 public:
  ScopedBrotliSetting() : previous_brotli_(GetBrotli()) { SetBrotli(true); }
  ~ScopedBrotliSetting() { SetBrotli(previous_brotli_); }

 private:
  bool previous_brotli_;
};
```
