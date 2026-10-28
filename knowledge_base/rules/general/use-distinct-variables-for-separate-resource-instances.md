---
name: pdfium/use-distinct-variables-for-separate-resource-instances
description: When handling distinct resource instances, documents, or lifecycle stages in a function or test, declare separate named variables instead of reassigning one variable
rubric: readability
severity: should_fix
---

**Rule.** When handling distinct resource instances, documents, or lifecycle
stages (such as original vs. saved documents or pages) in a function or test,
declare distinct, descriptively named variables (e.g. `saved_page` vs. `page`,
`saved_doc` vs. `doc`) instead of reusing and reassigning a single variable
across stages.

**Why.** Reusing and reassigning a single variable across different lifecycle
phases or resource contexts obscures which instance is being operated on and
increases the risk of subtle lifetime bugs or using stale handles.

## Examples

Bad:

```cpp
FPDF_PAGE page = LoadPage(0);
// ...
UnloadPage(page);
ASSERT_TRUE(OpenSavedDocument());
page = LoadSavedPage(0);
```

Good:

```cpp
FPDF_PAGE page = LoadPage(0);
// ...
UnloadPage(page);
ASSERT_TRUE(OpenSavedDocument());
FPDF_PAGE saved_page = LoadSavedPage(0);
```
