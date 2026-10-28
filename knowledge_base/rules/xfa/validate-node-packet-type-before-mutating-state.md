---
name: pdfium/xfa/validate-node-packet-type-before-mutating-state
description: Validate XFA node packet types (via GetPacketType()) before mutating state, linking template associations, or calling CloneTemplateToForm(), and check clone results before insertion
rubric: correctness
severity: should_fix
---

**Rule.** In XFA DOM processing, cloning, and data-merging routines, validate
input and child node packet types (via GetPacketType() ==
XFA_PacketType::Template or expected packet type) before modifying object state,
establishing node relationships (such as SetTemplateNode()), or calling
CloneTemplateToForm(). Avoid deferring packet type checks after intermediate
mutations have occurred. Additionally, check that CloneTemplateToForm() return
values are non-null before inserting them into parent containers (e.g., via
InsertChildAndNotify()).

**Why.** In XFA DOM trees, child nodes or arguments are not guaranteed to belong
to the expected packet type. CXFA_Node::CloneTemplateToForm() requires packet_
== XFA_PacketType::Template, so invoking it on non-template nodes causes
failures or crashes. Furthermore, mutating node state or establishing
associations before validating packet types leaves the DOM in an inconsistent,
partially mutated state if a subsequent check bails out, and inserting unchecked
null clones risks null pointer dereferences.

## Examples

Bad:

```cpp
// Variant 1: Mutating state / associations before validating packet type
CXFA_Node* XFA_NodeMerge_CloneOrMergeContainer(
    CXFA_Document* pDocument, CXFA_Node* pFormParent,
    CXFA_Node* pTemplateNode, bool bRecursive) {
  if (pExistingNode)
    pExistingNode->SetTemplateNode(pTemplateNode);
  CXFA_Node* pNewNode = pTemplateNode->CloneTemplateToForm(false);
  return pNewNode;
}

// Variant 2: Unverified child packet type and unchecked clone insertion
for (CXFA_Node* pChild = pTemplateNode->GetFirstChild(); pChild;
     pChild = pChild->GetNextSibling()) {
  if (XFA_DataMerge_NeedGenerateForm(pChild, true)) {
    CXFA_Node* pNewChild = pChild->CloneTemplateToForm(true);
    pNewNode->InsertChildAndNotify(pNewChild, nullptr);
  }
}
```

Good:

```cpp
// Variant 1: Validate packet type at entry before mutations
CXFA_Node* XFA_NodeMerge_CloneOrMergeContainer(
    CXFA_Document* pDocument, CXFA_Node* pFormParent,
    CXFA_Node* pTemplateNode, bool bRecursive) {
  if (pTemplateNode->GetPacketType() != XFA_PacketType::Template)
    return nullptr;
  if (pExistingNode)
    pExistingNode->SetTemplateNode(pTemplateNode);
  CXFA_Node* pNewNode = pTemplateNode->CloneTemplateToForm(false);
  return pNewNode;
}

// Variant 2: Verify child is Template packet and check clone before insertion
for (CXFA_Node* pChild = pTemplateNode->GetFirstChild(); pChild;
     pChild = pChild->GetNextSibling()) {
  if (pChild->GetPacketType() == XFA_PacketType::Template &&
      XFA_DataMerge_NeedGenerateForm(pChild, true)) {
    CXFA_Node* pNewChild = pChild->CloneTemplateToForm(true);
    if (pNewChild)
      pNewNode->InsertChildAndNotify(pNewChild, nullptr);
  }
}
```
