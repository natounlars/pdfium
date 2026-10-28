---
name: pdfium/prefer-stable-scenario-based-test-helper-names
description: When defining test helper functions ahead of planned behavior changes or bug fixes, name helpers after the test scenario rather than interim behavior
rubric: readability
severity: should_fix
---

**Rule.** When writing test helper functions or verification routines across
multi-CL chains or ahead of planned behavior changes, name helpers after the
input scenario or properties under test rather than transient or buggy interim
output behaviors. Use stable, scenario-based names to avoid unnecessary renaming
churn across stacked CLs when subsequent changes fix the behavior.

**Why.** Naming test helpers after temporary or buggy interim behavior forces
immediate renaming churn across multi-CL series and test suites once subsequent
changes implement the correct behavior. Stable, scenario-based names clearly
describe what is being tested and remain valid before and after the fix.

## Examples

Bad:

```cpp
// Bad: Helper name reflects temporary/buggy interim behavior ahead of a fix.
void AssertLeftToRightLayoutForEnglishAndHebrew(const CPVT_Section& section) {
  // Verifies interim layout behavior before bidirectional text fix.
}
```

Good:

```cpp
// Good: Stable name describes the test scenario, remaining valid across fixes.
void AssertEnglishAndHebrewLayout(const CPVT_Section& section) {
  // Verifies layout behavior for the English and Hebrew scenario.
}
```
