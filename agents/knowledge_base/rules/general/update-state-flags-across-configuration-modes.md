---
name: pdfium/update-state-flags-across-configuration-modes
description: When updating configuration or handler state across multiple modes or versions, set boolean flags directly from condition expressions rather than conditionally setting them only when true
rubric: correctness
severity: should_fix
---

**Rule.** When configuring or updating handler, mapper, or object state that
supports multiple versions or modes, set boolean flags directly using the
condition expression (or explicitly handle both positive and negative branches)
rather than conditionally invoking setters only when a specific mode or version
matches. Avoid leaving flags set to true if an existing object or handler is
subsequently reconfigured to a version or mode where the flag should be
disabled.

**Why.** Conditionally setting a state flag only when a specific mode or version
is active leaves the flag in a stale enabled state if the same object is later
reconfigured or switched to another mode. Setting the flag directly with the
evaluated boolean condition ensures the internal state is properly updated and
reset across all configuration transitions.

## Examples

Bad:

```cpp
// Leaves SkipFontEnumeration enabled if reconfigured from version 2 to 1.
if (font_infoExt->version == 2) {
  mapper->SetSkipFontEnumeration(true);
}
```

Good:

```cpp
// Correctly sets true for version 2 and resets to false for other versions.
mapper->SetSkipFontEnumeration(font_infoExt->version == 2);
```
