---
name: pdfium/xfa/consistent-camelcase-for-p-prefixed-pointer-params
description: When naming pointer parameters using the 'p' prefix in XFA code, use CamelCase after the prefix (such as pNode rather than pnode)
rubric: readability
severity: nit
---

**Rule.** When declaring or modifying pointer parameters that use the 'p' prefix
convention in XFA and related subsystems, use CamelCase after the 'p' prefix
(e.g. pNode, pParam, pSender) rather than all-lowercase identifiers (e.g. pnode,
pparam). Maintain consistent casing across all parameters and sibling method
declarations.

**Why.** Inconsistent casing in parameter names degrades code readability and
breaks uniformity with surrounding methods and subsystem conventions where
pointer parameters systematically use the 'p' prefix followed by CamelCase.

## Examples

Bad:

```cpp
void HandleWidgetEvent(CXFA_Node* pnode, CXFA_EventParam* pParam);
```

Good:

```cpp
void HandleWidgetEvent(CXFA_Node* pNode, CXFA_EventParam* pParam);
```
