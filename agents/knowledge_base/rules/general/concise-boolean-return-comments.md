---
name: pdfium/concise-boolean-return-comments
description: When commenting boolean return values on function declarations, prefer concise phrasing like 'Returns whether' or 'Returns true if' over redundantly detailing both true and false outcomes
rubric: readability
severity: nit
---

**Rule.** When documenting boolean return values on function declarations, use
concise phrasing such as 'Returns whether <condition/action>.' or 'Returns true
if <condition>.' instead of redundantly detailing both true and false outcomes
(such as 'Returns true to X, false to Y'). When the false outcome is simply the
negation of the documented condition, omit the redundant false clause.

**Why.** Redundantly describing both positive and negative outcomes in boolean
return comments adds unnecessary verbosity without providing additional
information. Concise phrasing stating what the boolean condition represents
keeps interface contracts clear, uniform, and easy to scan.

## Examples

Bad:

```cpp
// Returns true to continue processing, false to abort layout immediately.
bool SubmitContentItem(CXFA_ContentLayoutItem* pContentLayoutItem,
                       CXFA_ContentLayoutProcessor::Result eStatus);
```

Good:

```cpp
// Returns whether the caller should continue processing.
bool SubmitContentItem(CXFA_ContentLayoutItem* pContentLayoutItem,
                       CXFA_ContentLayoutProcessor::Result eStatus);
```
