---
name: pdfium/avoid-duplicating-format-strings-for-optional-suffixes
description: When formatting strings with optional suffixes across conditional branches, format the common prefix once and append the suffix instead of duplicating format strings
rubric: design
severity: nit
---

**Rule.** Do not duplicate an entire string format specification and argument
list across conditional branches when one formatted variant is an extended
version of another. Format the common prefix once into a string variable and
conditionally append the optional suffix or extension.

**Why.** Duplicating long format strings and parameter lists across branches
introduces redundant boilerplate and increases the risk of subtle divergence
when format specifiers or argument lists are updated. Formatting the shared base
once and appending optional suffixes clarifies control flow and isolates
optional formatting.

## Examples

Bad:

```cpp
if (!utc_time) {
  return ByteString::Format("D:%04d%02d%02d%02d%02d%02d",
                            local_time.tm_year + 1900, local_time.tm_mon + 1,
                            local_time.tm_mday, local_time.tm_hour,
                            local_time.tm_min, local_time.tm_sec);
}
return ByteString::Format(
    "D:%04d%02d%02d%02d%02d%02d%c%02d'%02d'", local_time.tm_year + 1900,
    local_time.tm_mon + 1, local_time.tm_mday, local_time.tm_hour,
    local_time.tm_min, local_time.tm_sec, offset_minutes < 0 ? '-' : '+',
    abs_offset_minutes / kMinutesPerHour,
    abs_offset_minutes % kMinutesPerHour);
```

Good:

```cpp
ByteString date = ByteString::Format(
    "D:%04d%02d%02d%02d%02d%02d", local_time.tm_year + 1900,
    local_time.tm_mon + 1, local_time.tm_mday, local_time.tm_hour,
    local_time.tm_min, local_time.tm_sec);
if (!utc_time) {
  return date;
}
date += ByteString::Format("%c%02d'%02d'", offset_minutes < 0 ? '-' : '+',
                           abs_offset_minutes / kMinutesPerHour,
                           abs_offset_minutes % kMinutesPerHour);
return date;
```
