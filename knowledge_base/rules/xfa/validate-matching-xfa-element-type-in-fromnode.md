---
name: pdfium/xfa/validate-matching-xfa-element-type-in-fromnode
description: When implementing or modifying XFA node downcasting helpers (such as FromNode()), verify that the GetElementType() check matches the target class's XFA_Element tag
rubric: correctness
severity: should_fix
---

**Rule.** In XFA static downcasting helpers (such as FromNode()), verify that
the GetElementType() check tests for the exact XFA_Element tag corresponding to
the target derived class. When creating or updating downcast helpers, ensure the
checked element type is not mismatched due to copy-paste errors.

**Why.** Checking the wrong XFA_Element tag in FromNode() rejects valid
instances by returning nullptr and risks invalid static_cast downcasting of
mismatched node objects, causing type confusion and crashes.

## Examples

Bad:

```cpp
CXFA_Variables* CXFA_Variables::FromNode(CXFA_Node* pNode) {
  return pNode && pNode->GetElementType() == XFA_Element::Script
             ? static_cast<CXFA_Variables*>(pNode)
             : nullptr;
}
```

Good:

```cpp
CXFA_Variables* CXFA_Variables::FromNode(CXFA_Node* pNode) {
  return pNode && pNode->GetElementType() == XFA_Element::Variables
             ? static_cast<CXFA_Variables*>(pNode)
             : nullptr;
}
```
