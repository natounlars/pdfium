---
name: pdfium/no-localtime-r-on-fuchsia
description: When resolving local time on Fuchsia, do not use POSIX localtime_r or standard C time functions; use ICU or platform services instead.
rubric: correctness
severity: should_fix
---

**Rule.** Do not use POSIX localtime_r, localtime, or standard C library time
routines to resolve local timezone or local time on Fuchsia. Use ICU or platform
internationalization services instead, or provide a stub with an attributed
tracking bug TODO.

**Why.** Fuchsia's C library does not support local timezone resolution via
standard POSIX functions such as localtime_r. Calling POSIX time routines on
Fuchsia fails or produces incorrect time data.

## Examples

Bad:

```cpp
#elif BUILDFLAG(IS_FUCHSIA)
  timespec ts;
  int status = timespec_get(&ts, TIME_UTC);
  CHECK(status != 0);

  struct tm st;
  localtime_r(&ts.tv_sec, &st);
  utLocal.wYear = st.tm_year + 1900;
```

Good:

```cpp
#elif BUILDFLAG(IS_FUCHSIA)
  // TODO(crbug.com/pdfium/1775): Implement using ICU.
```
