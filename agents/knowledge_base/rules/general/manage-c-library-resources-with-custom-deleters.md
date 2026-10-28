---
name: pdfium/manage-c-library-resources-with-custom-deleters
description: Wrap C library resources in std::unique_ptr using stateless <Type>Deleter structs at namespace scope with inline operator(), avoiding raw pointers or function pointers
rubric: readability
severity: should_fix
---

**Rule.** Manage resources, handles, and contexts allocated by third-party C
libraries (such as Brotli, FreeType, libtiff, OpenJPEG, LittleCMS, ICU, and
HarfBuzz) using `std::unique_ptr` rather than owning raw pointers and manual
cleanup calls. Initialize the smart pointer directly with the resource creation
function, and define a `using Scoped<Type> = std::unique_ptr<Type,
<Type>Deleter>` type alias.

When defining custom deleters for `std::unique_ptr`:
1. **Use a stateless functor struct**: Define a dedicated `struct` with `operator()` instead of using function pointers with `decltype(&FreeFunction)`.
2. **Naming and declaration**: Declare as `struct` (public by default) and name explicitly after the managed type as `<Type>Deleter` (e.g., `BrotliDecoderStateDeleter`), avoiding truncated or generic names like `<Subsystem>Deleter`.
3. **Scope**: Declare deleter structs at namespace or top-level file scope (or in an anonymous namespace in `.cc` files) rather than as `private` nested structs inside an enclosing class.
4. **Inline trivial methods**: Define trivial member functions (like `operator()`) inline directly within the struct body rather than separating declaration and out-of-line definition.

**Why.** C library handles require explicit release functions upon destruction,
and managing them with raw pointers or delayed wrapping risks resource leaks on
early error returns. Direct `std::unique_ptr` initialization guarantees
immediate RAII ownership.

Using stateless functor structs instead of function pointers leverages empty base optimization (`sizeof(std::unique_ptr)` remains 1 pointer instead of 2) and allows default construction without passing function pointer arguments at every call site. Explicit `<Type>Deleter` naming prevents naming collisions across subsystems. Declaring deleters at namespace scope prevents access-control and template instantiation issues during smart pointer destruction across compilation units, and inlining trivial `operator()` definitions inside the struct eliminates unnecessary file-local boilerplate.

## Examples

Bad:

```cpp
// Bad 1: Raw pointer ownership with manual cleanup risks leaks on error paths.
BrotliDecoderState* raw_state =
    BrotliDecoderCreateInstance(nullptr, nullptr, nullptr);
if (!raw_state || !Initialize(raw_state)) {
  BrotliDecoderDestroyInstance(raw_state);
  return {};
}

// Bad 2: Using function pointers doubles unique_ptr size and requires passing deleter args.
using ScopedBrotli =
    std::unique_ptr<BrotliDecoderState, decltype(&BrotliDecoderDestroyInstance)>;
ScopedBrotli state(BrotliDecoderCreateInstance(nullptr, nullptr, nullptr),
                   &BrotliDecoderDestroyInstance);

// Bad 3: Private nested class with out-of-line operator() definition.
class BrotliDecoder {
 private:
  struct BrotliDeleter {
    void operator()(BrotliDecoderState* ptr) const;
  };
  std::unique_ptr<BrotliDecoderState, BrotliDeleter> state_;
};
void BrotliDecoder::BrotliDeleter::operator()(BrotliDecoderState* ptr) const {
  BrotliDecoderDestroyInstance(ptr);
}
```

Good:

```cpp
// Good: Stateless deleter struct at namespace scope with inline operator(),
// explicitly named after the managed type, paired with a Scoped type alias.
struct BrotliDecoderStateDeleter {
  void operator()(BrotliDecoderState* ptr) const {
    BrotliDecoderDestroyInstance(ptr);
  }
};

using ScopedBrotliDecoderState =
    std::unique_ptr<BrotliDecoderState, BrotliDecoderStateDeleter>;

class BrotliDecoder {
 public:
  bool Init() {
    state_.reset(BrotliDecoderCreateInstance(nullptr, nullptr, nullptr));
    return state_ && Initialize(state_.get());
  }

 private:
  ScopedBrotliDecoderState state_;
};
```
