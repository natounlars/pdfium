---
name: pdfium/return-directly-from-switch-default
description: 'In switch statements mapping cases to return values or assignments, return or assign directly from cases and default: instead of breaking to trailing returns'
rubric: readability
severity: nit
---

**Rule.** When a switch statement maps cases directly to return values or
variable assignments, return or assign directly within each case (grouping cases
with identical outcomes) and handle fallbacks or impossible paths directly
inside default: (by returning/assigning the fallback value or calling
NOTREACHED()). Avoid pre-initializing variables or breaking out via break; to
duplicate trailing returns or fallback statements outside the switch.

**Why.** Returning or assigning directly within switch cases and the default:
branch makes control flow explicit, symmetrical, and self-contained within the
switch. It eliminates redundant trailing returns, unnecessary break statements,
and dead-store pre-initializations, while allowing impossible enumerator paths
to terminate cleanly with NOTREACHED().

## Examples

Bad:

```cpp
// Bad: Breaking to a duplicate trailing return instead of grouping cases
switch (jpx_info.colorspace) {
  case OPJ_CLRSPC_UNKNOWN:
  case OPJ_CLRSPC_UNSPECIFIED:
    break;
  case OPJ_CLRSPC_SRGB:
    return JpxDecodeAction::kUseRgb;
  case OPJ_CLRSPC_SYCC:
  case OPJ_CLRSPC_EYCC:
    return JpxDecodeAction::kDoNothing;
  default:
    return JpxDecodeAction::kDoNothing;
}
return JpxDecodeAction::kDoNothing;

// Bad: Pre-initializing or breaking in default: to a trailing return/assignment
const char* format = "";
switch (font_type) {
  case FaceFormat::TrueType:
    format = "TrueType";
    break;
  default:
    break;
}
```

Good:

```cpp
// Good: Group matching cases and handle default with NOTREACHED()
switch (jpx_info.colorspace) {
  case OPJ_CLRSPC_UNKNOWN:
  case OPJ_CLRSPC_UNSPECIFIED:
  case OPJ_CLRSPC_SYCC:
  case OPJ_CLRSPC_EYCC:
    return JpxDecodeAction::kDoNothing;
  case OPJ_CLRSPC_SRGB:
    return JpxDecodeAction::kUseRgb;
  default:
    NOTREACHED();
}

// Good: Assign or return fallback directly inside default:
const char* format;
switch (font_type) {
  case FaceFormat::TrueType:
    format = "TrueType";
    break;
  default:
    format = "";
    break;
}
```
