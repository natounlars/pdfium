---
name: pdfium/deps/use-vars-for-deps-revisions
description: When defining dependency revisions in DEPS, declare variables in vars with accurate 3-line buffer comments, reference via Var(), sort entries alphabetically, and append '@' to URLs
rubric: readability
severity: should_fix
---

**Rule.** In `DEPS`, define all dependency revisions and package versions in the
top-level `vars` dictionary (e.g., `<name>_revision` or `<name>_version`) and
reference them using `Var(...)` in `deps`, avoiding inline commit hashes.
Precede each dependency revision variable in `vars` with the standard three-line
commit-queue buffer comment and ensure it explicitly names the specific
dependency being defined (e.g., '# the commit queue can handle CLs rolling
<dep_name>'), rather than leaving a stale copied name. Keep entries within both
`vars` and `deps` sorted in alphabetical order by key. When constructing
repository URLs in `deps`, append the `@` revision delimiter directly to the end
of the URL string literal (e.g., `'/repo.git@' + Var('...')`) rather than
concatenating `'@'` as a separate string literal.

**Why.** Centralizing revisions in `vars` enables automated commit queue
dependency rolling, while maintaining accurate dependency names in three-line
non-changing buffer comments documents each entry clearly and prevents git merge
conflicts between concurrent automated rolls. Alphabetical sorting across `vars`
and `deps` ensures definitions stay organized and scannable, and appending `@`
directly to repository URL string literals prevents redundant concatenations and
maintains uniform formatting.

## Examples

Bad:

```cpp
# Out of alphabetical order, hardcoded inline hash, and stale CQ buffer comment:
vars = {
  'rust_revision': '7052bd3aa0eba2d3d701b7a76219e3b04770540e',
  # Three lines of non-changing comments so that
  # the commit queue can handle CLs rolling freetype
  # and whatever else without interference from each other.
  'fp16_revision': '0a92994d729ff76a58f692d3028ca1b64b145d91',
}

deps = {
  # Standalone '@' concatenation and inline revision:
  'third_party/llvm-libc/src':
      Var('chromium_git') + '/external/github.com/llvm/llvm-project/libc.git' + '@' +
      Var('llvm_libc_revision'),
  'third_party/fuchsia-gn-sdk': {
    'url': Var('chromium_git') +
        '/chromium/src/third_party/fuchsia-gn-sdk.git@' +
        '0d6902558d92fe3d49ba9a8f638ddea829be595b',
  },
}
```

Good:

```cpp
# Sorted alphabetically with correct CQ buffer comments and Var() references:
vars = {
  # Three lines of non-changing comments so that
  # the commit queue can handle CLs rolling fp16
  # and whatever else without interference from each other.
  'fp16_revision': '0a92994d729ff76a58f692d3028ca1b64b145d91',
  'fuchsia_gn_sdk_revision': '0d6902558d92fe3d49ba9a8f638ddea829be595b',
  'llvm_libc_revision': '7052bd3aa0eba2d3d701b7a76219e3b04770540e',
  'rust_revision': '7052bd3aa0eba2d3d701b7a76219e3b04770540e',
}

deps = {
  'third_party/fuchsia-gn-sdk': {
    'url': Var('chromium_git') +
        '/chromium/src/third_party/fuchsia-gn-sdk.git@' +
        Var('fuchsia_gn_sdk_revision'),
  },
  'third_party/llvm-libc/src':
      Var('chromium_git') + '/external/github.com/llvm/llvm-project/libc.git@' +
      Var('llvm_libc_revision'),
}
```
