---
name: pdfium/rename-generalized-classes-to-container-agnostic-names
description: When generalizing classes or utilities to support multiple container types, rename type-specific identifiers to container-agnostic names
rubric: readability
severity: should_fix
---

**Rule.** Do not retain narrow, concrete container names (such as `Vector`,
`Array`, or `String`) in class, struct, type alias, or file names after
generalizing them via templates or polymorphic adapters to support multiple
container backings. Rename the generalized entities to reflect
container-agnostic semantics (e.g., using `Container` or `Span`) and provide
type-specific aliases only where backwards compatibility or caller convenience
is needed.

**Why.** Retaining a specific container name (such as `VectorStream`) on an
abstraction that now accepts diverse backing types (e.g., `DataVector`,
`FixedSizeDataVector`, `ByteString`, or memory-mapped buffers) is a misleading
misnomer that obscures the API's flexibility and misleads maintainers about its
requirements.

## Examples

Bad:

```cpp
// Bad: The class is templated on any container type (e.g. DataVector,
// ByteString, MappedDataBytes) but retains the narrow 'Vector' name.
template <typename Container>
class CFX_ReadOnlyVectorStream final : public CFX_ReadOnlySpanStream {
 public:
  explicit CFX_ReadOnlyVectorStream(Container data)
      : CFX_ReadOnlySpanStream(pdfium::make_span(data)),
        data_(std::move(data)) {}

 private:
  Container data_;
};
```

Good:

```cpp
// Good: The generalized template uses a container-agnostic name, and
// type-specific aliases can be provided for common instantiations.
template <typename Container>
class CFX_ReadOnlyContainerStream final : public CFX_ReadOnlySpanStream {
 public:
  explicit CFX_ReadOnlyContainerStream(Container data)
      : CFX_ReadOnlySpanStream(pdfium::make_span(data)),
        data_(std::move(data)) {}

 private:
  Container data_;
};

using CFX_ReadOnlyByteStringStream = CFX_ReadOnlyContainerStream<ByteString>;
```
