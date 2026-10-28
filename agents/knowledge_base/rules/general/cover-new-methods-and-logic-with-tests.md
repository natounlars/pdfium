---
name: pdfium/cover-new-methods-and-logic-with-tests
description: When adding new methods, accessors, or refactoring parser and business logic, include unit or embedder tests exercising the behavior and boundary edge cases
rubric: testing
severity: should_fix
---

**Rule.** Accompany newly added methods, accessors, and refactored parsing or
business logic with dedicated unit tests or embedder tests. Ensure test coverage
explicitly exercises new behavior, modified branches, and boundary edge cases
(such as delimiters, empty inputs, or end-of-input conditions) to prevent
regressions.

**Why.** Untested methods, refactored branches, and unexercised boundary
conditions risk silent behavioral regressions and lower overall project code
coverage. Adding tests ensures APIs and parsers behave consistently across edge
cases and protects against breaking changes.

## Examples

Bad:

```cpp
// 1. Added new method and parsing logic without accompanying test coverage:
uint32_t CPDF_Parser::GetTrailerObjectNumber() const {
  return m_pSyntax->GetTrailerObjectNumber();
}

// 2. Refactored parser branch without test coverage for lone delimiters or EOF:
if (cur_position_ >= data_.size()) {
  return ByteStringView(data_.subspan(start_position, cur_position_ - start_position));
}
```

Good:

```cpp
// 1. Accompany newly added methods with unit test coverage:
TEST(CPDF_ParserTest, GetTrailerObjectNumber) {
  auto parser = std::make_unique<CPDF_Parser>();
  const CPDF_CrossRefTable* cross_ref_table = parser->GetCrossRefTable();
  ASSERT_TRUE(cross_ref_table);
  EXPECT_EQ(7u, cross_ref_table->trailer_object_number());
  EXPECT_EQ(7u, parser->GetTrailerObjectNumber());
}

// 2. Add targeted unit tests for refactored boundary edge cases:
STR_IN_OUT_CASE(">", ">"),
STR_IN_OUT_CASE(">> end ", ">>"),
```
