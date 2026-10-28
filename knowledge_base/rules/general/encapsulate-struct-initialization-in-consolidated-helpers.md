---
name: pdfium/encapsulate-struct-initialization-in-consolidated-helpers
description: When consolidating repeated struct setup logic into a shared helper function, transfer struct zero-initialization and is_aggregate_v compile-time assertions into the helper.
rubric: design
severity: should_fix
---

**Rule.** When consolidating repeated struct setup or wrapper logic into a
shared helper function, move all struct zero-initializations (e.g. `= {}` or
`*ptr = {}`) and accompanying compile-time checks (such as
`static_assert(std::is_aggregate_v<...>)`) directly into the shared helper. Do
not leave structs uninitialized at call sites or rely on callers to perform
aggregate initialization and verification.

**Why.** Encapsulating full zero-initialization and aggregate static assertions
inside the helper guarantees that every call site consistently constructs fully
zero-initialized structs and catches non-aggregate type changes at compile time,
eliminating uninitialized field hazards.

## Examples

Bad:

```cpp
// Helper leaves struct initialization and verification to callers.
RetainPtr<CFX_Face> OpenFace(FT_Library library, const FT_Open_Args* args) {
  FXFT_FaceRec* rec = nullptr;
  if (FT_Open_Face(library, args, 0, &rec) != 0) {
    return nullptr;
  }
  return pdfium::MakeRetain<CFX_Face>(rec);
}

// Caller creates uninitialized struct without static_assert.
FT_Open_Args ft_args;
ft_args.flags = FT_OPEN_STREAM;
ft_args.stream = ft_stream.get();
return OpenFace(library, &ft_args);
```

Good:

```cpp
// Helper encapsulates zero-initialization and static_assert check.
RetainPtr<CFX_Face> OpenFaceFromStream(FT_Library library,
                                      FT_Stream stream) {
  *stream = {};
  static_assert(std::is_aggregate_v<std::remove_pointer_t<FT_Stream>>);

  FT_Open_Args ft_args = {};
  static_assert(std::is_aggregate_v<decltype(ft_args)>);
  ft_args.flags = FT_OPEN_STREAM;
  ft_args.stream = stream;

  FXFT_FaceRec* rec = nullptr;
  if (FT_Open_Face(library, &ft_args, 0, &rec) != 0) {
    return nullptr;
  }
  return pdfium::MakeRetain<CFX_Face>(rec);
}
```
