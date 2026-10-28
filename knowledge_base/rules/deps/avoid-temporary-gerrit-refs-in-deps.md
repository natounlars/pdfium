---
name: pdfium/deps/avoid-temporary-gerrit-refs-in-deps
description: When updating dependency revisions in DEPS, reference canonical Git commit hashes rather than temporary Gerrit change refs (refs/changes/...) before landing
rubric: design
severity: should_fix
---

**Rule.** In DEPS, do not commit temporary Gerrit patchset references (such as
'refs/changes/...') for dependency revisions. Before landing, wait for companion
CLs to merge into their upstream repositories and update the pinned dependency
revision to the landed canonical Git commit hash.

**Why.** Temporary Gerrit patchset refs are useful for trybot testing against
unmerged companion CLs, but they are ephemeral and cannot be reliably fetched by
downstream mirrors or fresh checkouts. Pinning canonical Git commit hashes
ensures reproducible and permanent dependency checkouts.

## Examples

Bad:

```cpp
# In vars:
'pdfium_tests_revision': 'refs/changes/53/142853/8',
```

Good:

```cpp
# In vars:
'pdfium_tests_revision': '282089c64969a79e8d32b35b5ef27e3bc64f092b',
```
