---
name: pdfium/update-existing-regression-test-expectations
description: When fixing a bug with an existing regression test or pending TODO expectation, update the existing test rather than adding duplicate tests
rubric: testing
severity: nit
---

**Rule.** When resolving a bug or failure that already has an existing
regression test (such as an embedder or unit test with ASSERT_DEATH, crash
expectations, or a pending TODO), update the assertions and expectations of the
existing test to reflect the fix. Do not add a redundant new test covering the
same scenario while leaving the existing test or its TODO in place.

**Why.** Updating existing regression tests ensures pending test expectations
(such as death tests or temporary failure checks) are validated and converted
into active passing tests upon resolution. Adding separate duplicate tests
leaves stale TODOs and dead expectations in the test suite while needlessly
increasing test execution time and maintenance overhead.

## Examples

Bad:

```cpp
// In cpdf_parser_unittest.cpp:
TEST_F(ParserXRefTest, XrefTableObjectIndicesTooBig) {
  // Redundant new test exercising the bug fix...
}

// In cpdf_parser_embeddertest.cpp:
TEST_F(CPDFParserEmbedderTest, Bug457855936) {
  // TODO(crbug.com/457855936): After this is fixed, change to ASSERT_FALSE.
  ASSERT_DEATH(OpenDocument("bug_457855936.pdf"), "");
}
```

Good:

```cpp
// In cpdf_parser_embeddertest.cpp:
TEST_F(CPDFParserEmbedderTest, Bug457855936) {
  ASSERT_FALSE(OpenDocument("bug_457855936.pdf"));
}
```
