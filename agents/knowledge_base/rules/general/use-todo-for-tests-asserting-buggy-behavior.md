---
name: pdfium/use-todo-for-tests-asserting-buggy-behavior
description: In tests asserting known buggy or suboptimal behavior, annotate assertions with tracking TODOs stating expected outcomes and name imperfect output constants descriptively
rubric: readability
severity: nit
---

**Rule.** When writing unit, embedder, or integration test assertions that
verify known buggy, legacy, or suboptimal behavior as a baseline, annotate the
assertion with a standard `TODO(crbug.com/<id>)` tracking bug comment rather
than leaving commented-out assertions or using ad-hoc markers like `// NOTE:` or
`// (BUG)`. Explicitly state the function or API name and the expected return
value or behavior once fixed (e.g. `// TODO(crbug.com/<id>): FunctionName()
should return X.`), avoiding vague phrasing like 'needs improvement' or 'true
value is X'. Additionally, when defining constants for expected output in such
tests, name the constant descriptively after the specific defect or output
characteristic (such as `kMissingSpaceResult` or `kTruncatedOutput`) rather than
using vague placeholders like `kNeedsImprovementResult` or `kBadResult`.

**Why.** Commented-out assertions bitrot without running in CI, while ad-hoc
markers or unmarked buggy assertions fail to link to issue trackers and mislead
readers into believing defective behavior is intended. Furthermore, vague TODO
comments and generic placeholder names like `kNeedsImprovementResult` or
`kBadResult` obscure what defect is actually being verified and force developers
to guess what the code should do. Specific TODO annotations and descriptive
constant names ensure test baselines are self-documenting and easy to update
when bugs are fixed.

## Examples

Bad:

```cpp
// 1. Commented-out future assertion or ad-hoc BUG comment:
// Line 2: RTL (BUG)
EXPECT_GT(section.GetWordFromArray(i)->fWordX,
          section.GetWordFromArray(i + 1)->fWordX);

// 2. Vague TODO comment without naming the function or expected outcome:
// TODO(crbug.com/40643656): This value needs improvement, true value is 1.
EXPECT_EQ(0, FPDFText_CountChars(textpage.get()));

// 3. Vague placeholder identifier for imperfect test output:
// TODO(crbug.com/1234): Replace once fixed.
static constexpr char kNeedsImprovementResult[] = "localact";
EXPECT_THAT(pdfium::span(buffer).first<kExpectedSize>(),
            ElementsAreArray(kNeedsImprovementResult));
```

Good:

```cpp
// 1. Structured TODO tracking bug describing intended behavior:
// TODO(crbug.com/534486929): Line 2: RTL (BUG). This should resolve to LTR
// once paragraph-level Bidi evaluation is implemented.
EXPECT_GT(section.GetWordFromArray(i)->fWordX,
          section.GetWordFromArray(i + 1)->fWordX);

// 2. Specific TODO stating the exact API and expected return value:
// TODO(crbug.com/40643656): FPDFText_CountChars() should return 1.
EXPECT_EQ(0, FPDFText_CountChars(textpage.get()));

// 3. Descriptive constant naming the specific flaw being captured:
// TODO(crbug.com/1234): Replace with "local act" once space handling is fixed.
static constexpr char kMissingSpaceResult[] = "localact";
EXPECT_THAT(pdfium::span(buffer).first<kExpectedSize>(),
            ElementsAreArray(kMissingSpaceResult));
```
