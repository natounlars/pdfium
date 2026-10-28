---
name: pdfium/factor-shared-test-setup-into-fixtures
description: When multiple test cases share common resource initialization or teardown logic, factor the shared lifecycle into a testing::Test fixture class
rubric: design
severity: nit
---

**Rule.** Encapsulate shared test setup, teardown, and resource lifecycle
management (such as temporary file creation and cleanup) into a testing::Test
fixture class or helper utility rather than duplicating boilerplate across
individual TEST() cases.

**Why.** Duplicating setup and teardown logic across individual test cases
increases boilerplate, risks incomplete or skipped cleanup when tests fail
early, and complicates test maintenance when shared setup requirements change.

## Examples

Bad:

```cpp
TEST(MappedDataBytes, CreateEmpty) {
  char temp_name[] = "/tmp/pdfium_empty_XXXXXX";
  int fd = mkstemp(temp_name);
  ASSERT_GE(fd, 0);
  close(fd);

  auto mapping = MappedDataBytes::Create(temp_name);
  ASSERT_TRUE(mapping);
  // ...
  unlink(temp_name);
}

TEST(MappedDataBytes, CreateNormal) {
  char temp_name[] = "/tmp/pdfium_normal_XXXXXX";
  int fd = mkstemp(temp_name);
  ASSERT_GE(fd, 0);
  // ...
  unlink(temp_name);
}
```

Good:

```cpp
class MappedDataBytesTest : public testing::Test {
 public:
  void SetUp() override {
    fd_ = mkstemp(temp_name_);
    ASSERT_GE(fd_, 0);
  }

  void TearDown() override {
    if (fd_ != -1) {
      close(fd_);
    }
    unlink(temp_name_);
  }
  // ...
};

TEST_F(MappedDataBytesTest, CreateEmpty) {
  WriteAndClose({});
  auto mapping = Create();
  // ...
}
```
