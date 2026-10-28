---
name: pdfium/reuse-extracted-variable-over-re-evaluation
description: Reuse extracted local variables or already-assigned struct fields across subsequent statements instead of redundantly re-evaluating expressions or declaring single-use temporary forwarding variables
rubric: readability
severity: should_fix
---

**Rule.** When an expression is evaluated into a local variable or struct
member, reference that assigned variable or field in all subsequent statements
and related fields instead of redundantly re-evaluating the expression or
re-calling getters. Additionally, when populating struct or coordinate members
(e.g., across parallel conditional branches), assign the first field directly
from the expression and copy from that field to subsequent members rather than
introducing intermediate single-use local variables solely to forward values.

**Why.** Redundantly re-evaluating expressions or re-calling getters incurs
unnecessary computation, risks state divergence or re-entrancy issues, and
obscures relationships between related values. Similarly, declaring single-use
intermediate local variables solely to forward values into multiple struct
members adds clutter and disrupts structural symmetry across conditional
branches. Directly assigning and copying between fields clarifies data flow and
keeps code concise.

## Examples

Bad:

```cpp
// Redundantly re-evaluating an expression after extracting it:
const ByteString dest_name = pRuntime->ToByteStringReentrant(params[0]);
RetainPtr<const CPDF_Array> dest_array = CPDF_NameTree::LookupNamedDest(
    document, pRuntime->ToByteStringReentrant(params[0]));

// Redundantly re-calling getters when initializing related fields:
ptHead.x = word.CaretX();
ptHead.y = word.AscentY();
ptFoot.x = word.CaretX();
ptFoot.y = word.DescentY();

// Declaring redundant temporary locals across branches to forward struct values:
if (pIterator->GetWord(word)) {
  ptHead.x = word.GetCaretX();
  ptFoot.x = ptHead.x;
} else if (pIterator->GetLine(line)) {
  float fX = pIterator->GetLineCaretX(line);
  ptHead.x = fX;
  ptFoot.x = fX;
}
```

Good:

```cpp
// Reusing the extracted local variable:
const ByteString dest_name = pRuntime->ToByteStringReentrant(params[0]);
RetainPtr<const CPDF_Array> dest_array =
    CPDF_NameTree::LookupNamedDest(document, dest_name);

// Reusing the already-assigned coordinate field:
ptHead.x = word.CaretX();
ptHead.y = word.AscentY();
ptFoot.x = ptHead.x;
ptFoot.y = word.DescentY();

// Assigning the struct field directly and copying across parallel branches:
if (pIterator->GetWord(word)) {
  ptHead.x = word.GetCaretX();
  ptFoot.x = ptHead.x;
} else if (pIterator->GetLine(line)) {
  ptHead.x = pIterator->GetLineCaretX(line);
  ptFoot.x = ptHead.x;
}
```
