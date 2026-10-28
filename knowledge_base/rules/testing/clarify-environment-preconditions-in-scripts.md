---
name: pdfium/testing/clarify-environment-preconditions-in-scripts
description: When documenting environment preconditions and setup steps in automation scripts, clearly specify whether operations accommodate fresh environments or reset dirty ones.
rubric: readability
severity: nit
---

**Rule.** In setup, deployment, and test automation scripts, clearly describe
environment preconditions and initialization steps in comments. Disambiguate
whether an operation is handling a fresh or newly created environment (such as
creating missing remote directories) or cleaning and resetting an existing dirty
environment, avoiding ambiguous terms like 'clean environment'.

**Why.** Ambiguous phrasing like 'so we can run on a clean emulator' leaves
unclear whether a script performs cleanup on dirty environments or creates
missing directory trees on fresh environments, confusing maintainers about
prerequisites and failure modes.

## Examples

Bad:

```cpp
# `adb push` functions differently depending upon existence of remote
# directories. Create these first so we can run on a clean emulator.
adb shell mkdir -p ${REMOTE_TEST_DIR}/testing
adb shell mkdir -p ${REMOTE_TEST_DIR}/third_party
```

Good:

```cpp
# `adb push` functions differently depending upon existence of remote
# directories. Ensure these exist, even on a newly-created emulator.
adb shell mkdir -p ${REMOTE_TEST_DIR}/testing
adb shell mkdir -p ${REMOTE_TEST_DIR}/third_party
```
