---
name: pdfium/testing/avoid-defensive-validation-in-test-setters
description: When writing setters in test environments, fixtures, or test helpers, assign values unconditionally instead of defensively filtering or ignoring invalid inputs
rubric: correctness
severity: should_fix
---

**Rule.** In test environments, test fixtures, mocks, and test helper classes,
do not add defensive guards or validation checks in setters that silently reject
or ignore invalid inputs. Assign values unconditionally so that unit and
integration tests can intentionally supply invalid, negative, or boundary values
to verify error handling and edge cases.

**Why.** Defensive validation in test infrastructure prevents tests from
configuring invalid states needed for negative and boundary testing. Silent
early returns also cause tests attempting to verify invalid inputs to run
against stale state.

## Examples

Bad:

```cpp
void EmbedderTestEnvironment::SetVersion(int version) {
  // Anti-pattern: defensive guard prevents testing negative/zero versions.
  if (version <= 0) {
    return;
  }
  version_ = version;
}
```

Good:

```cpp
void EmbedderTestEnvironment::SetVersion(int version) {
  // Allow any value so tests can exercise error handling and edge cases.
  version_ = version;
}
```
