---
name: pdfium/test-malformed-and-boundary-inputs
description: When writing unit tests for parsers, decoders, tokenizers, or text processing utilities, include test cases for malformed, invalid, truncated, and boundary inputs
rubric: testing
severity: should_fix
---

**Rule.** When writing or updating unit tests for parsers, tokenizers, decoders,
string formatters, or text-processing utilities (such as `CPDF_SimpleParser`,
`CPDF_SyntaxParser`, `CFX_BidiResolver`, or UTF decoders), include test cases
that exercise malformed, invalid, truncated, and boundary inputs in addition to
valid happy paths. Explicitly test boundary conditions—including isolated
single-character tokens, delimiters at the end of the input buffer (e.g. `<` or
`>`), unclosed token sequences (e.g. `<unclosed`), empty or whitespace-only
inputs, unpaired UTF-16 surrogates, invalid escape sequences, and out-of-bounds
line offsets. Verify that the code handles error conditions gracefully (e.g.,
returning an error, empty result, or safe fallback) rather than crashing,
hanging, or misparsing.

**Why.** Parsers, tokenizers, and text decoders frequently encounter corrupted,
truncated, or hostile input in real-world PDF documents, and buffer-indexing
logic is prone to off-by-one and termination bugs. Unit tests that only verify
well-formed happy paths miss critical edge cases in error handling and buffer
boundaries, risking infinite loops, crashes, memory safety bugs, or silent
regressions during refactoring.

## Examples

Bad:

```cpp
// 1. Only testing well-formed input and empty string for text resolver:
TEST(fxcrt, BidiResolverPureLTR) {
  auto resolver = CFX_BidiResolver::Create(
      u"abc", CFX_BidiResolver::ParagraphDirection::kLeftToRight);
  ASSERT_TRUE(resolver);
  auto runs = resolver->GetVisualRunsForLine(0, 3);
  ASSERT_EQ(1u, runs.size());
}

// 2. Parser test data missing boundary delimiters and unclosed tokens:
static const StrFuncTestData kTestData[] = {
    STR_IN_OUT_CASE("hello", "hello"),
    STR_IN_OUT_CASE("<tag>", "<tag>"),
};
```

Good:

```cpp
// 1. Testing invalid UTF-16 surrogate sequences and out-of-bounds offsets:
TEST(fxcrt, BidiResolverInvalidUTF16) {
  auto resolver = CFX_BidiResolver::Create(
      u"\xDC00\xDC00", CFX_BidiResolver::ParagraphDirection::kLeftToRight);
  ASSERT_TRUE(resolver);
  EXPECT_THAT(resolver->GetVisualRunsForLine(0, 2),
              ElementsAre(CFX_BidiResolver::ResolvedRun{0, 2, false}));
  EXPECT_TRUE(resolver->GetVisualRunsForLine(10, 2).empty());
}

// 2. Explicitly testing boundary inputs, lone delimiters, and unclosed tokens:
static const StrFuncTestData kTestData[] = {
    STR_IN_OUT_CASE("", ""),
    STR_IN_OUT_CASE("<", "<"),
    STR_IN_OUT_CASE(">", ">"),
    STR_IN_OUT_CASE("<unclosed", "<unclosed"),
};
```
