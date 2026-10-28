---
name: pdfium/fpdfsdk/calculate-timezone-offset-via-mday
description: When calculating time zone offsets between local and UTC time for the same moment, compute day differences via tm_mday with wrap-around instead of epoch conversion
rubric: design
severity: should_fix
---

**Rule.** When calculating the time zone offset between local time and UTC time
representing the same moment in time, calculate the day difference by comparing
`tm_mday` with ±1 wrap-around handling instead of implementing full calendar or
epoch day conversions.

**Why.** Because local time and UTC time for the same moment in time differ by
at most the world's maximum timezone offsets (-12h to +14h), their calendar
dates can differ by at most ±1 day. A full Gregorian calendar or epoch day
conversion algorithm introduces unnecessary complexity and code size when
comparing `tm_mday` with wrap-around handling (>1 -> -1, <-1 -> 1) accurately
calculates the day difference.

## Examples

Bad:

```cpp
int64_t DaysSinceEpoch(const tm& time) {
  int year = time.tm_year + 1900;
  const int month = time.tm_mon + 1;
  const int day = time.tm_mday;
  year -= month <= 2 ? 1 : 0;
  const int era = (year >= 0 ? year : year - 399) / 400;
  const unsigned year_of_era = static_cast<unsigned>(year - era * 400);
  const unsigned month_of_year =
      static_cast<unsigned>(month > 2 ? month - 3 : month + 9);
  const unsigned day_of_year =
      (153 * month_of_year + 2) / 5 + static_cast<unsigned>(day) - 1;
  const unsigned day_of_era =
      year_of_era * 365 + year_of_era / 4 - year_of_era / 100 + day_of_year;
  return era * 146097 + static_cast<int>(day_of_era) - 719468;
}

int FXSYS_TimeZoneOffsetInMinutes(const tm& local_time, const tm& utc_time) {
  const int64_t day_offset =
      DaysSinceEpoch(local_time) - DaysSinceEpoch(utc_time);
  return static_cast<int>(day_offset * kMinutesPerDay +
                          (local_time.tm_hour - utc_time.tm_hour) *
                              kMinutesPerHour +
                          local_time.tm_min - utc_time.tm_min);
}
```

Good:

```cpp
int FXSYS_TimeZoneOffsetInMinutes(const tm& local_time, const tm& utc_time) {
  int day_offset = local_time.tm_mday - utc_time.tm_mday;
  if (day_offset > 1) {
    day_offset = -1;
  } else if (day_offset < -1) {
    day_offset = 1;
  }

  return day_offset * kMinutesPerDay +
         (local_time.tm_hour - utc_time.tm_hour) * kMinutesPerHour +
         (local_time.tm_min - utc_time.tm_min);
}
```
