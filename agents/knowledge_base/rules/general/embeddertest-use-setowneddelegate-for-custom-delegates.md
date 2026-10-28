---
name: pdfium/embeddertest-use-setowneddelegate-for-custom-delegates
description: In EmbedderTest test cases, install custom delegates using SetOwnedDelegate<T>() rather than stack allocation or raw pointers to prevent use-after-free during TearDown
rubric: safety
severity: should_fix
---

**Rule.** In test cases inheriting from `EmbedderTest`, install custom
`EmbedderTest::Delegate` instances using `SetOwnedDelegate<T>()` instead of
allocating delegates on the stack or passing raw pointers via local variables.
Access the installed delegate via the reference returned by
`SetOwnedDelegate<T>()` or `GetDelegate()`.

**Why.** `EmbedderTest` can invoke delegate callbacks or retain references to
the delegate when closing documents or cleaning up environments in `TearDown()`.
Stack-allocated delegates are destroyed when the test function exits before
`TearDown()` executes, leading to dangling pointer dereferences and
use-after-free bugs.

## Examples

Bad:

```cpp
TEST_F(FPDFFormFillEmbedderTest, Bug620428) {
  EmbedderTestTimerHandlingDelegate delegate;
  SetDelegate(&delegate);
  ASSERT_TRUE(OpenDocument("bug_620428.pdf"));
  // `delegate` is destroyed at test exit before TearDown().
}
```

Good:

```cpp
TEST_F(FPDFFormFillEmbedderTest, Bug620428) {
  auto& delegate = SetOwnedDelegate<EmbedderTestTimerHandlingDelegate>();
  ASSERT_TRUE(OpenDocument("bug_620428.pdf"));
  // Fixture owns the delegate and keeps it alive through TearDown().
}
```
