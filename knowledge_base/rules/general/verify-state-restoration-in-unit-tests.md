---
name: pdfium/verify-state-restoration-in-unit-tests
description: When testing methods or helpers that internally modify and restore state, verify in unit tests that the original state is preserved after the call
rubric: testing
severity: should_fix
---

**Rule.** When testing methods, accessors, or helpers that internally alter and
restore mutable object state (such as iterator positions, cursor locations,
stream offsets, or cached flags), verify in unit tests that the object's
original state is properly preserved or restored after the call.

**Why.** Methods that temporarily mutate internal or caller-visible state and
rely on cleanup guards or manual reset logic can corrupt object state if
restoration fails or is skipped on early returns. Explicitly asserting that
state is restored ensures that side-effect-free contracts are upheld and
prevents subtle state-leak regressions.

## Examples

Bad:

```cpp
it->SetAt(CPVT_WordPlace(0, 0, -1));
ASSERT_TRUE(it->GetLine(line));
EXPECT_FLOAT_EQ(0.0f, it->GetLineCaretX(line));
```

Good:

```cpp
it->SetAt(CPVT_WordPlace(0, 0, -1));
ASSERT_TRUE(it->GetLine(line));
EXPECT_FLOAT_EQ(0.0f, it->GetLineCaretX(line));
EXPECT_EQ(CPVT_WordPlace(0, 0, -1), it->GetWordPlace());
```
