---
name: pdfium/handle-test-helper-failure-with-sentinel
description: When invoking test helper subroutines, wrap void helpers in ASSERT_NO_FATAL_FAILURE and propagate non-void helper failures via sentinels with ADD_FAILURE or testing::AssertionResult
rubric: correctness
severity: should_fix
---

**Rule.** When test execution depends on helper subroutines, ensure helper
assertion and setup failures are explicitly propagated to prevent outer tests
from continuing with invalid state or crashing. For void helper subroutines
executing fatal `ASSERT_*` assertions, wrap caller invocations in
`ASSERT_NO_FATAL_FAILURE(...)` (or check `HasFatalFailure()`). For non-void
helpers where `ASSERT_*` cannot return a value, signal failures using
`ADD_FAILURE()` with empty/null sentinels (such as `std::nullopt` or `nullptr`)
that callers verify with `ASSERT_*`, or design the helper to return
`testing::AssertionResult`.

**Why.** In GoogleTest, `ASSERT_*` macros expand to a void return (`return;`),
exiting only the immediate helper function rather than aborting the caller test.
Without failure propagation, an assertion failure in a helper allows the test to
silently continue executing against invalid state, leading to confusing
cascading failures or crashes. In non-void helpers, `ASSERT_*` cannot return a
value, and falling through after failed `EXPECT_*` checks causes secondary
null-pointer dereferences or crashes.

## Examples

Bad:

```cpp
// Bad: void helper called without ASSERT_NO_FATAL_FAILURE
void SetupWidget(CPDFSDK_Widget* annot) {
  ASSERT_TRUE(annot);
  widget_ = annot;
}
TEST_F(WidgetTest, DoAction) {
  SetupWidget(GetWidget());  // Continues on failure and crashes on next line.
  EXPECT_TRUE(widget_->IsValid());
}

// Bad: non-void helper falling through or using redundant EXPECT_*
std::optional<Page> InitPage() {
  if (!page_) {
    EXPECT_TRUE(page_);  // Redundant check in error branch.
    return std::nullopt;
  }
  return page_;
}
```

Good:

```cpp
// Good: wrap void helper in ASSERT_NO_FATAL_FAILURE
void SetupWidget(CPDFSDK_Widget* annot) {
  ASSERT_TRUE(annot);
  widget_ = annot;
}
TEST_F(WidgetTest, DoAction) {
  ASSERT_NO_FATAL_FAILURE(SetupWidget(GetWidget()));
  EXPECT_TRUE(widget_->IsValid());
}

// Good: non-void helper uses ADD_FAILURE and caller asserts sentinel
std::optional<Page> InitPage() {
  if (!page_) {
    ADD_FAILURE();
    return std::nullopt;
  }
  return page_;
}
TEST_F(PageTest, Render) {
  std::optional<Page> page = InitPage();
  ASSERT_TRUE(page.has_value());
}
```
