---
name: pdfium/omit-cargo-build-scripts
description: When integrating Rust or CXX bridge code, do not check in Cargo build.rs build scripts since GN manages all builds
rubric: readability
severity: should_fix
---

**Rule.** Do not check in Cargo build.rs build scripts when adding or
integrating Rust or CXX bridge code into the repository. Configure Rust
compilation and CXX bindings directly in BUILD.gn targets (such as
rust_static_library with cxx_bindings), as GN executes all builds and build.rs
scripts are unused dead code.

**Why.** PDFium builds all Rust targets and CXX bindings through GN rather than
Cargo. Cargo build.rs scripts are not executed by GN, so checking them in
introduces confusing dead code.

## Examples

Bad:

```cpp
// build.rs
fn main() {
    cxx_build::bridge("src/main.rs")
        .file("src/outlines.cpp")
        .compile("cxx-outlines");
}
```

Good:

```cpp
# BUILD.gn
rust_static_library("skrifa_cxx") {
  crate_root = "src/main.rs"
  sources = [ "src/main.rs" ]
  cxx_bindings = [ crate_root ]
}
```
