---
name: pdfium/deps/omit-unused-upstream-packages
description: When importing or updating toolchain packages in DEPS from upstream, omit unused packages and match companion package download conditions to the primary compiler
rubric: correctness
severity: should_fix
---

**Rule.** When porting, updating, or rolling toolchain, CIPD, or GCS
dependencies in `DEPS` from upstream repositories (such as Chromium), do not
include packages or objects that PDFium does not use. For required companion
toolchain packages (such as `llvmobjdump`), ensure their download `condition`
matches the platform's primary compiler package (`clang`) instead of copying
upstream cross-compilation conditions that omit the tool on host builds.

**Why.** Filtering unused packages saves sync time and disk space, while
aligning companion toolchain download conditions with the primary compiler
ensures required tools are downloaded during host builds without relying on
cross-compilation flags.

## Examples

Bad:

```cpp
# Bad: Importing unused packages and copying upstream cross-compilation conditions.
'third_party/llvm-build/Release+Asserts': {
  'dep_type': 'gcs',
  'bucket': 'chromium-browser-clang',
  'objects': [
    {
      'object_name': 'Linux_x64/clang-tidy-llvmorg-24.tar.xz',
      'condition': 'host_os == "linux" and checkout_clang_tidy',
    },
    {
      'object_name': 'Win/llvmobjdump-llvmorg-24.tar.xz',
      'condition': '(checkout_linux or checkout_mac) and host_os == "win"',
    },
  ],
}
```

Good:

```cpp
# Good: Omit unused packages and match companion conditions to the primary compiler.
'third_party/llvm-build/Release+Asserts': {
  'dep_type': 'gcs',
  'bucket': 'chromium-browser-clang',
  'objects': [
    {
      'object_name': 'Linux_x64/clang-llvmorg-24.tar.xz',
      'condition': 'host_os == "linux" and non_git_source',
    },
    {
      'object_name': 'Win/llvmobjdump-llvmorg-24.tar.xz',
      'condition': 'host_os == "win"',
    },
  ],
}
```
