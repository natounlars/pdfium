---
name: pdfium/consistent-caller-vs-callee-precondition-validation
description: When designing function preconditions, establish a consistent caller or callee validation contract across call sites and assert caller-filtered invariants in the callee with CHECK
rubric: design
severity: should_fix
---

**Rule.** Establish a consistent division of responsibility for precondition
validation between callers and callees across all call sites, avoiding mixed
patterns where some callers pre-check while others rely on silent callee error
returns. When delegating filtering or validity checks to callers, enforce the
required invariant in the callee with an assertion (such as CHECK or DCHECK)
rather than returning fallback or error values.

**Why.** Mixing caller-side filtering with silent callee fallbacks creates an
ambiguous interface contract and obscures whether invalid inputs are expected or
represent logic bugs. Enforcing preconditions explicitly in the callee with
assertions catches contract violations immediately and prevents redundant or
missed caller checks.

## Examples

Bad:

```cpp
// Callee returns nullptr on precondition failure while some callers redundantly check:
CXFA_Node* CXFA_Node::CloneTemplateToForm(bool bRecursive) {
  if (m_ePacket != XFA_PacketType::Template) {
    return nullptr;
  }
  // ... cloning logic ...
}

// Caller A pre-checks, but Caller B omits the check and relies on nullptr return:
if (pNode->GetPacketType() == XFA_PacketType::Template) {
  CXFA_Node* pClone = pNode->CloneTemplateToForm(true);
}
```

Good:

```cpp
// Callers consistently filter valid inputs, and callee asserts the invariant:
if (pNode->GetPacketType() == XFA_PacketType::Template) {
  CXFA_Node* pClone = pNode->CloneTemplateToForm(true);
}

CXFA_Node* CXFA_Node::CloneTemplateToForm(bool bRecursive) {
  CHECK_EQ(m_ePacket, XFA_PacketType::Template);
  // ... cloning logic ...
}
```
