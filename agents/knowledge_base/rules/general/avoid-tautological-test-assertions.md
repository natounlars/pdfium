---
name: pdfium/avoid-tautological-test-assertions
description: When writing unit test assertions, avoid tautological checks against internal formulas or mirrored struct fields and assert against concrete expected values
rubric: testing
severity: should_fix
---

**Rule.** In unit and integration test assertions (such as EXPECT_EQ, ASSERT_EQ,
and EXPECT_FLOAT_EQ), assert against concrete, independently determined expected
values rather than tautological expressions that replicate the tested function's
internal calculation or compare against trivially mirrored struct fields or
input variables. Do not validate an accessor, calculation, or helper by
comparing its result directly against its own internal terms or copied
parameters.

**Why.** Asserting against internal formula terms or mirrored struct members
validates only self-consistency rather than actual correctness, turning the
check into a vacuous tautology that passes even when underlying logic or
coordinate calculations are broken. Using concrete, independently calculated
values ensures regressions and incorrect implementations are caught.

## Examples

Bad:

```cpp
// Bad: Tautologically recomputes the internal formula used by CaretX().
EXPECT_EQ(word.CaretX(), word.location().x + word.width());

// Bad: Compares against a struct field that GetLineCaretX() trivially mirrors.
ASSERT_TRUE(it->GetLine(line));
EXPECT_FLOAT_EQ(line.ptLine.x, it->GetLineCaretX(line));
```

Good:

```cpp
// Good: Asserts against an independently computed, concrete expected value.
EXPECT_EQ(15.0f, word.CaretX());

// Good: Asserts against an explicit concrete literal coordinate.
ASSERT_TRUE(it->GetLine(line));
EXPECT_FLOAT_EQ(0.0f, it->GetLineCaretX(line));
```
