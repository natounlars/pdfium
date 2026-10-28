---
name: pdfium/deps/include-deps-roll-details-in-cl-description
description: When rolling dependencies or toolchains, document exact revision ranges, toolchain transitions, manual DEPS adjustments, and accompanying build file changes with upstream CL URLs in the CL description
rubric: readability
severity: should_fix
---

**Rule.** When rolling or updating dependencies or toolchains in DEPS—including
multi-dependency rolls, package version bumps, and Clang/LLVM/Rust toolchain
package rolls (even when only the packaging subversion suffix changes)—document
every modified dependency and toolchain in the CL description with complete roll
details (dependency path, commit range, commit count, git log URL, toolchain
package revision transition such as 'Roll clang+rust <old_rev>:<new_rev>', and
roll-dep command). Ensure documented revision ranges, commit counts, and package
version strings match the exact revisions and versions pinned in DEPS.
Additionally, when a roll CL includes manual non-roll DEPS adjustments (such as
modifying download conditions, package objects, hooks, or variable definitions)
or accompanying build configuration changes (such as adding or removing source
sets, configs, or flags in BUILD.gn), explicitly describe those modifications
and cite the relevant upstream CL URLs in the commit description.

**Why.** Synchronizing the CL description with the exact dependency revisions
and toolchain package versions pinned in DEPS prevents stale or unintended
revisions from landing and keeps project history traceable for diagnosing
compiler and build regressions. Documenting manual DEPS adjustments and
accompanying BUILD.gn changes alongside upstream CL links provides essential
context for future maintainers and archeologists investigating why build
configurations, source sets, or download conditions were altered.

## Examples

Bad:

```cpp
// Multi-dep roll omitting toolchain package transitions and manual DEPS changes:
Roll clang, libc++, libc++abi, llvm-libc, buildtools, and abseil-cpp

Roll tools/clang/ f0aeeca2d..82e9daa58 (8 commits)

// Mismatched roll revision or package version in CL description vs DEPS:
Commit message: Update ninja to 1.11.1.chromium.2
DEPS: 'ninja_version': 'version:2@1.11.1.chromium.1',

// Dependency roll with build edits omitting explanation and upstream CL URL:
Roll third_party/skia/ 029100f6e..a5070bdfb (152 commits)
Created with: roll-dep third_party/skia
(BUILD.gn updated to add effects source set without explanation or upstream reference)
```

Good:

```cpp
// Complete roll details with toolchain versions, manual DEPS adjustments, and build edits:
Roll clang, libc++, libc++abi, llvm-libc, buildtools, and abseil-cpp

Besides rolling, also:
* Make conditions for objects in third_party/llvm-build/Release+Asserts consistent with chromium/src.
* Update skia/BUILD.gn to include src/effects/colorfilters source set moved in upstream CL [1].

Roll tools/clang/ f0aeeca2d..82e9daa58 (8 commits)
https://chromium.googlesource.com/chromium/src/tools/clang.git/+log/f0aeeca2d..82e9daa58

Roll clang+rust llvmorg-22-init-14273-gea10026b-1:llvmorg-22-init-14273-gea10026b-4

[1] https://skia-review.googlesource.com/c/skia/+/705224
```
