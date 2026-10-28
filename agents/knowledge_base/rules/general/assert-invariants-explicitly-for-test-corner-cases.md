---
name: pdfium/assert-invariants-explicitly-for-test-corner-cases
description: When writing unit tests for edge and corner cases (such as empty inputs), explicitly assert state invariants and post-conditions rather than relying on internal implementation assumptions
rubric: testing
severity: should_fix
---

**Rule.** In unit and integration tests, explicitly assert state invariants and
post-conditions for edge and corner cases (such as empty inputs, zero lengths,
or boundary values) rather than omitting assertions under the assumption that
internal implementation details preserve state. Verify that object state,
cursors, positions, or sizes remain in their expected valid states after
edge-case operations.

**Why.** Omitting assertions for edge or corner cases under the assumption that
internal implementation details guarantee the state will not change makes tests
brittle and incomplete. Explicitly testing post-conditions across all cases
protects against silent state corruption and regressions when underlying
implementations or refactorings change internal behavior.

## Examples

Bad:

```cpp
// Bad: Assumes empty input leaves word place / cursor unchanged without asserting it.
vt.SetText(L"");
vt.RearrangeAll();
CPVT_Line line;
it->SetAt(kFirstWordPlace);
ASSERT_TRUE(it->GetLine(line));
EXPECT_FLOAT_EQ(0.0f, it->GetLineCaretX(line));
// Omitted check on it->GetWordPlace()
```

Good:

```cpp
// Good: Explicitly asserts that word place invariant is maintained for empty input.
vt.SetText(L"");
vt.RearrangeAll();
CPVT_Line line;
it->SetAt(kFirstWordPlace);
ASSERT_TRUE(it->GetLine(line));
EXPECT_FLOAT_EQ(0.0f, it->GetLineCaretX(line));
EXPECT_EQ(kFirstWordPlace, it->GetWordPlace());
```
