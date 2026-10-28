---
name: pdfium/document-scope-of-seemingly-redundant-script-steps
description: When writing multi-step script operations or file transfers where subsequent steps appear redundant with earlier broad commands, document their distinct scopes in comments
rubric: readability
severity: nit
---

**Rule.** When writing or modifying multi-step operations or file transfers in
automation and test scripts (such as shell or Python scripts) where subsequent
commands appear redundant with earlier broad or wildcard commands, add
explanatory comments describing the distinct scope or purpose of each step (such
as clarifying that an earlier wildcard push is shallow and subsequent steps
handle excluded nested targets or overrides).

**Why.** Without explanatory comments, reviewers and maintainers may assume
explicit file copies or sync steps are redundant with an earlier wildcard
command and mistakenly attempt to deduplicate or remove them.

## Examples

Bad:

```cpp
# Push build artifacts to the remote target device.
adb push --sync ${LOCAL_BUILD_DIR}/* ${REMOTE_EXE_DIR}/

adb push ${LOCAL_BUILD_DIR}/pdfium_unittests__dist/pdfium_unittests \
    ${REMOTE_EXE_DIR}/pdfium_unittests
```

Good:

```cpp
# Shallow-push the top level of the build directory to pick up things
# like v8 snapshots and dependent shared libraries.
adb push --sync ${LOCAL_BUILD_DIR}/* ${REMOTE_EXE_DIR}/

# Push additional test binaries, replacing python invoker placeholders.
# These were excluded in the shallow push above.
adb push ${LOCAL_BUILD_DIR}/pdfium_unittests__dist/pdfium_unittests \
    ${REMOTE_EXE_DIR}/pdfium_unittests
```
