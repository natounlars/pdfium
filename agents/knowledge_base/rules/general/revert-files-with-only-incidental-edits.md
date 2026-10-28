---
name: pdfium/revert-files-with-only-incidental-edits
description: When functional changes in a file are dropped from a CL, revert the entire file rather than leaving leftover incidental comments or formatting edits
rubric: change_scope
severity: should_fix
---

**Rule.** When functional or substantive modifications in a file are dropped
from a CL, revert that file completely from the diff. Do not leave stray
incidental comments, whitespace tweaks, or unrelated drive-by edits in files
where substantive changes are no longer being made.

**Why.** Leaving minor incidental edits in files where primary changes were
abandoned introduces scope creep, clutters the review diff, and pollutes git
blame history with unrelated commits.

## Examples

Bad:

```cpp
// Substantive changes in cfx_fontmapper.cpp were dropped from the CL,
// but an incidental comment edit remains in the diff:
   if (!skip_font_enumeration_) {
     font_info_->EnumFontList(this);
   }
+  // Always set the list_loaded_ bool to true to prevent retries.
   list_loaded_ = true;
```

Good:

```cpp
// The file is fully reverted (e.g. via git restore) when its substantive
// changes are dropped, keeping the CL diff focused on related files.
```
