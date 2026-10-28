---
name: pdfium/initialize-members-via-constructor-initializer-list
description: Use member initializer lists or in-class initializers rather than constructor body assignments, declare immutable member fields const, and extract helpers for complex initialization
rubric: readability
severity: should_fix
---

**Rule.** Initialize class and struct member variables in constructor member
initializer lists (or via in-class default member initializers) rather than
assigning to them inside the constructor body, and declare immutable data
members `const` when they are initialized during construction and never modified
throughout the lifetime of the object. Reserve constructor bodies for
non-initialization setup logic, validation checks, or computations that cannot
be expressed in initializer lists. For complex or multi-step container or array
initialization, extract an anonymous namespace helper function that returns the
initialized value directly into the initializer list.

**Why.** Assigning member variables in the constructor body causes members to be
default-constructed before being reassigned, adding redundant initialization
overhead. Initializer lists and in-class initializers allow declaring immutable
data members `const` (preventing accidental reassignment or mutation in member
functions, enforcing immutability at compile time, and documenting class
invariants) and support types without default constructors or assignment
operators (such as references and const fields). Extracting pure helper
functions keeps constructor initializer lists clean and constructor bodies
concise.

## Examples

Bad:

```cpp
// Bad: Assigning in constructor body instead of initializer list, missing const qualifiers.
class JBig2State {
 public:
  JBig2State(uint8_t code_len, uint32_t seed);
 private:
  std::unique_ptr<CJBig2_ArithIntDecoder> decoder_;
  uint8_t symbol_code_len_;
  std::array<uint32_t, kN> mt_;
};

JBig2State::JBig2State(uint8_t code_len, uint32_t seed) {
  decoder_ = std::make_unique<CJBig2_ArithIntDecoder>();
  symbol_code_len_ = code_len;
  mt_[0] = seed;
  for (uint32_t i = 1; i < kN; ++i) {
    mt_[i] = ComputeState(mt_[i - 1], i);
  }
}

// Bad: Missing const on immutable member initialized in initializer list.
class ObjectDefinition {
 public:
  ObjectDefinition(ObjectType type, uint32_t id) : type_(type), id_(id) {}
 private:
  ObjectType type_;
  const uint32_t id_;
};
```

Good:

```cpp
// Good: Using member initializer list, const qualifiers on immutable fields, and helper for complex init.
class JBig2State {
 public:
  JBig2State(uint8_t code_len, uint32_t seed);
 private:
  const std::unique_ptr<CJBig2_ArithIntDecoder> decoder_;
  const uint8_t symbol_code_len_;
  const std::array<uint32_t, kN> mt_;
};

namespace {
std::array<uint32_t, kN> InitState(uint32_t seed) {
  std::array<uint32_t, kN> state;
  state[0] = seed;
  for (uint32_t i = 1; i < kN; ++i) {
    state[i] = ComputeState(state[i - 1], i);
  }
  return state;
}
}  // namespace

JBig2State::JBig2State(uint8_t code_len, uint32_t seed)
    : decoder_(std::make_unique<CJBig2_ArithIntDecoder>()),
      symbol_code_len_(code_len),
      mt_(InitState(seed)) {}

// Good: All immutable members declared const.
class ObjectDefinition {
 public:
  ObjectDefinition(ObjectType type, uint32_t id) : type_(type), id_(id) {}
 private:
  const ObjectType type_;
  const uint32_t id_;
};
```
