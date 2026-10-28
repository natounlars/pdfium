---
name: pdfium/name-state-tests-after-feature-not-predicate
description: When writing unit or embedder tests exercising broader state transitions and behaviors, name the test after the feature state rather than a specific getter predicate
rubric: readability
severity: nit
---

**Rule.** Name unit and embedder tests after the feature or state being tested
(such as `PageObjectActiveState`) rather than after a specific getter or query
method (such as `PageObjectIsActive`) when the test exercises multiple
operations, setters, rendering, or lifecycle transitions. Reserve getter- or
predicate-based test names strictly for focused unit tests that only verify the
query method itself.

**Why.** Naming a test after a single getter or query predicate when it
exercises comprehensive state transitions, mutation, rendering, and
serialization creates confusion about the test's intent and scope. A descriptive
noun phrase representing the state or feature clearly communicates what
functionality is covered.

## Examples

Bad:

```cpp
// Bad: Named after a single getter predicate despite testing multiple operations.
TEST_F(FPDFEditPageEmbedderTest, PageObjectIsActive) {
  // Exercises getter, setter, rendering, and saving behavior for active state.
  ScopedFPDFPageObject obj(FPDFPageObj_CreateNewPath(50, 50));
  EXPECT_TRUE(FPDFPageObj_GetIsActive(obj.get()));
  FPDFPageObj_SetIsActive(obj.get(), false);
  EXPECT_FALSE(FPDFPageObj_GetIsActive(obj.get()));
}
```

Good:

```cpp
// Good: Named with a descriptive noun phrase representing the tested feature/state.
TEST_F(FPDFEditPageEmbedderTest, PageObjectActiveState) {
  // Exercises getter, setter, rendering, and saving behavior for active state.
  ScopedFPDFPageObject obj(FPDFPageObj_CreateNewPath(50, 50));
  EXPECT_TRUE(FPDFPageObj_GetIsActive(obj.get()));
  FPDFPageObj_SetIsActive(obj.get(), false);
  EXPECT_FALSE(FPDFPageObj_GetIsActive(obj.get()));
}
```
