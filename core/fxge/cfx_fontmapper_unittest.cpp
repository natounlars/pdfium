// Copyright 2019 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fxge/cfx_fontmapper.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <numeric>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "core/fxcrt/fx_codepage.h"
#include "core/fxcrt/unowned_ptr.h"
#include "core/fxge/cfx_gemodule.h"
#include "core/fxge/cfx_substfont.h"
#include "core/fxge/cfx_threadfontcontext.h"
#include "core/fxge/freetype/fx_freetype.h"
#include "core/fxge/systemfontinfo_iface.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "testing/utils/file_util.h"
#include "testing/utils/path_service.h"

using testing::_;
using testing::DoAll;
using testing::ElementsAre;
using testing::InSequence;
using testing::Return;
using testing::WithArg;

class MockSystemFontInfo : public SystemFontInfoIface {
 public:
  MockSystemFontInfo() = default;
  ~MockSystemFontInfo() override = default;

  // SystemFontInfoIface:
  MOCK_METHOD(void, EnumFontList, (CFX_FontMapper*), (override));
  MOCK_METHOD(void*,
              MapFont,
              (CFX_FontMapper*, int, bool, FX_Charset, int, const ByteString&),
              (override));
  MOCK_METHOD(void*, GetFont, (const ByteString&), (override));
  MOCK_METHOD(size_t,
              GetFontData,
              (void*, uint32_t, pdfium::span<uint8_t>),
              (override));
  MOCK_METHOD(bool, GetFaceName, (void*, ByteString*), (override));
  MOCK_METHOD(bool, GetFontCharset, (void*, FX_Charset*), (override));
  MOCK_METHOD(void, DeleteFont, (void*), (override));
};

class ContendedSystemFontInfo final : public SystemFontInfoIface {
 public:
  ContendedSystemFontInfo() = default;
  ~ContendedSystemFontInfo() override = default;

  bool saw_overlapping_callback() const {
    return saw_overlapping_callback_.load(std::memory_order_relaxed);
  }

  int get_font_data_call_count() const {
    return get_font_data_call_count_.load(std::memory_order_relaxed);
  }

  void EnumFontList(CFX_FontMapper* pMapper) override {}

  void* MapFont(CFX_FontMapper* mapper,
                int weight,
                bool bItalic,
                FX_Charset charset,
                int pitch_family,
                const ByteString& face) override {
    EnterCallback();
    return nullptr;
  }

  void* GetFont(const ByteString& face) override {
    EnterCallback();
    return nullptr;
  }

  size_t GetFontData(void* hFont,
                     uint32_t table,
                     pdfium::span<uint8_t> buffer) override {
    EnterCallback();
    get_font_data_call_count_.fetch_add(1, std::memory_order_relaxed);
    return 0;
  }

  bool GetFaceName(void* hFont, ByteString* name) override {
    EnterCallback();
    return false;
  }

  bool GetFontCharset(void* hFont, FX_Charset* charset) override {
    EnterCallback();
    return false;
  }

  void DeleteFont(void* hFont) override { EnterCallback(); }

 private:
  void EnterCallback() {
    if (active_callbacks_.fetch_add(1, std::memory_order_acq_rel) != 0) {
      saw_overlapping_callback_.store(true, std::memory_order_relaxed);
    }
    for (int i = 0; i < 1000; ++i) {
      std::this_thread::yield();
    }
    active_callbacks_.fetch_sub(1, std::memory_order_acq_rel);
  }

  std::atomic<int> active_callbacks_{0};
  std::atomic<bool> saw_overlapping_callback_{false};
  std::atomic<int> get_font_data_call_count_{0};
};

class ReentrantLoadInstalledFontsSystemFontInfo final
    : public SystemFontInfoIface {
 public:
  void EnumFontList(CFX_FontMapper* mapper) override {
    reentrant_load_result_ = mapper->LoadInstalledFonts();
    mapper->AddInstalledFont("Arial", FX_Charset::kANSI);
  }

  CFX_FontMapper::InstalledFontLoadResult reentrant_load_result() const {
    return reentrant_load_result_;
  }

  void* MapFont(CFX_FontMapper* mapper,
                int weight,
                bool bItalic,
                FX_Charset charset,
                int pitch_family,
                const ByteString& face) override {
    return nullptr;
  }

  void* GetFont(const ByteString& face) override { return nullptr; }

  size_t GetFontData(void* hFont,
                     uint32_t table,
                     pdfium::span<uint8_t> buffer) override {
    return 0;
  }

  bool GetFaceName(void* hFont, ByteString* name) override { return false; }

  bool GetFontCharset(void* hFont, FX_Charset* charset) override {
    return false;
  }

  void DeleteFont(void* hFont) override {}

 private:
  CFX_FontMapper::InstalledFontLoadResult reentrant_load_result_{
      CFX_FontMapper::InstalledFontLoadResult::Status::kComplete, 0};
};

class ReplacingEnumerationSystemFontInfo final : public SystemFontInfoIface {
 public:
  explicit ReplacingEnumerationSystemFontInfo(
      std::unique_ptr<SystemFontInfoIface> replacement)
      : replacement_(std::move(replacement)) {}

  void EnumFontList(CFX_FontMapper* mapper) override {
    mapper->AddInstalledFont("OldBeforeReplacement", FX_Charset::kANSI);
    mapper->SetSystemFontInfo(std::move(replacement_));
    mapper->AddInstalledFont("OldAfterReplacement", FX_Charset::kANSI);
  }

  void* MapFont(CFX_FontMapper* mapper,
                int weight,
                bool bItalic,
                FX_Charset charset,
                int pitch_family,
                const ByteString& face) override {
    return nullptr;
  }

  void* GetFont(const ByteString& face) override { return nullptr; }

  size_t GetFontData(void* hFont,
                     uint32_t table,
                     pdfium::span<uint8_t> buffer) override {
    return 0;
  }

  bool GetFaceName(void* hFont, ByteString* name) override { return false; }

  bool GetFontCharset(void* hFont, FX_Charset* charset) override {
    return false;
  }

  void DeleteFont(void* hFont) override {}

 private:
  std::unique_ptr<SystemFontInfoIface> replacement_;
};

class ReplacingMapFontSystemFontInfo final : public SystemFontInfoIface {
 public:
  ReplacingMapFontSystemFontInfo(
      std::unique_ptr<SystemFontInfoIface> replacement,
      int* delete_font_count)
      : replacement_(std::move(replacement)),
        delete_font_count_(delete_font_count) {}

  void EnumFontList(CFX_FontMapper* mapper) override {}

  void* MapFont(CFX_FontMapper* mapper,
                int weight,
                bool bItalic,
                FX_Charset charset,
                int pitch_family,
                const ByteString& face) override {
    mapper->SetSystemFontInfo(std::move(replacement_),
                              /*skip_font_enumeration=*/true);
    return FontHandle();
  }

  void* GetFont(const ByteString& face) override { return nullptr; }

  size_t GetFontData(void* hFont,
                     uint32_t table,
                     pdfium::span<uint8_t> buffer) override {
    return 0;
  }

  bool GetFaceName(void* hFont, ByteString* name) override { return false; }

  bool GetFontCharset(void* hFont, FX_Charset* charset) override {
    return false;
  }

  void DeleteFont(void* hFont) override {
    EXPECT_EQ(FontHandle(), hFont);
    ++*delete_font_count_;
  }

 private:
  static void* FontHandle() { return reinterpret_cast<void*>(12345); }

  std::unique_ptr<SystemFontInfoIface> replacement_;
  UnownedPtr<int> const delete_font_count_;
};

class ReentrantDestructorSystemFontInfo final : public MockSystemFontInfo {
 public:
  ReentrantDestructorSystemFontInfo(CFX_FontMapper* mapper, bool* destroyed)
      : mapper_(mapper), destroyed_(destroyed) {}
  ~ReentrantDestructorSystemFontInfo() override {
    mapper_->PurgeUnusedFontData();
    *destroyed_ = true;
  }

 private:
  UnownedPtr<CFX_FontMapper> const mapper_;
  UnownedPtr<bool> const destroyed_;
};

class CountingDestructorSystemFontInfo final : public MockSystemFontInfo {
 public:
  explicit CountingDestructorSystemFontInfo(int* destruction_count)
      : destruction_count_(destruction_count) {}
  ~CountingDestructorSystemFontInfo() override { ++*destruction_count_; }

 private:
  UnownedPtr<int> const destruction_count_;
};

class ReplacingDestructorSystemFontInfo final : public MockSystemFontInfo {
 public:
  ReplacingDestructorSystemFontInfo(
      CFX_FontMapper* mapper,
      std::unique_ptr<SystemFontInfoIface> replacement,
      bool replacement_skips_enumeration,
      int* destruction_count)
      : mapper_(mapper),
        replacement_(std::move(replacement)),
        replacement_skips_enumeration_(replacement_skips_enumeration),
        destruction_count_(destruction_count) {}

  ~ReplacingDestructorSystemFontInfo() override {
    ++*destruction_count_;
    if (!replacement_) {
      return;
    }
    if (mapper_->AcceptsSystemFontInfoConfiguration()) {
      mapper_->SetSystemFontInfo(std::move(replacement_),
                                 replacement_skips_enumeration_);
    }
  }

 private:
  UnownedPtr<CFX_FontMapper> const mapper_;
  std::unique_ptr<SystemFontInfoIface> replacement_;
  const bool replacement_skips_enumeration_;
  UnownedPtr<int> const destruction_count_;
};

#if !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
class FontContextExitBarrier final {
 public:
  FontContextExitBarrier(std::promise<void>* at_thread_exit,
                         std::shared_future<void> purge_started)
      : at_thread_exit_(at_thread_exit),
        purge_started_(std::move(purge_started)) {}

  ~FontContextExitBarrier() {
    at_thread_exit_->set_value();
    purge_started_.wait();
  }

 private:
  UnownedPtr<std::promise<void>> const at_thread_exit_;
  std::shared_future<void> const purge_started_;
};
#endif

// Class that exposes private CFX_FontMapper methods.
class TestFontMapper : public CFX_FontMapper {
 public:
  TestFontMapper() = default;

  using CFX_FontMapper::AddFontCacheEntry;
  using CFX_FontMapper::AddTTCFontCacheEntry;
  using CFX_FontMapper::FontCacheEntryCountForTesting;
  using CFX_FontMapper::FontListLoadingForTesting;
  using CFX_FontMapper::GetCachedFace;
  using CFX_FontMapper::GetCachedTTCFace;
  using CFX_FontMapper::GetFontCacheEntry;
#ifdef PDF_ENABLE_XFA
  using CFX_FontMapper::XFAFontCacheEntryCountForTesting;
#endif
  using CFX_FontMapper::TTCFontCacheEntryCountForTesting;
  using CFX_FontMapper::UseExternalSubst;
  using CFX_FontMapper::UseInternalSubst;
};

class CFXFontMapperSystemFontInfoTest : public testing::Test {
 protected:
  CFXFontMapperSystemFontInfoTest() = default;
  ~CFXFontMapperSystemFontInfoTest() override = default;

  void SetUp() override {
    font_mapper_ = std::make_unique<TestFontMapper>();
    auto system_font_info = std::make_unique<MockSystemFontInfo>();
    system_font_info_ = system_font_info.get();
    font_mapper_->SetSystemFontInfo(std::move(system_font_info));
    font_mapper_->AddInstalledFont("dummy", FX_Charset::kANSI);
  }

  TestFontMapper& font_mapper() { return *font_mapper_; }
  MockSystemFontInfo& system_font_info() { return *system_font_info_; }

 private:
  // Must outlive `system_font_info_`.
  std::unique_ptr<TestFontMapper> font_mapper_;
  UnownedPtr<MockSystemFontInfo> system_font_info_;
};

// Deliberately give this global variable external linkage.
char g_maybe_changes = '\xff';

TEST(CFXFontMapperTest, MakeTag) {
  EXPECT_EQ(0x61626364u, CFX_FontMapper::MakeTag('a', 'b', 'c', 'd'));
  EXPECT_EQ(0x00000000u, CFX_FontMapper::MakeTag('\0', '\0', '\0', '\0'));
  EXPECT_EQ(0xfffe0a08u, CFX_FontMapper::MakeTag('\xff', '\xfe', '\n', '\b'));
  EXPECT_EQ(0xffffffffu,
            CFX_FontMapper::MakeTag('\xff', '\xff', '\xff', '\xff'));
  EXPECT_EQ(0xffffffffu,
            CFX_FontMapper::MakeTag(g_maybe_changes, '\xff', '\xff', '\xff'));
  EXPECT_EQ(0x6e616d65u, CFX_FontMapper::MakeTag('n', 'a', 'm', 'e'));
  EXPECT_EQ(0x4f532f32u, CFX_FontMapper::MakeTag('O', 'S', '/', '2'));
}

TEST(CFXFontMapperTest, AddInstalledFontBasic) {
  const char kFontName[] = "dummy";
  CFX_FontMapper font_mapper;
  font_mapper.SetSystemFontInfo(std::make_unique<MockSystemFontInfo>());

  font_mapper.AddInstalledFont(kFontName, FX_Charset::kANSI);
  EXPECT_EQ(1u, font_mapper.GetFaceSize());
  EXPECT_EQ(kFontName, font_mapper.GetFaceName(0));
}

TEST(CFXFontMapperTest, ReplacingSystemFontInfoInvalidatesProviderState) {
  TestFontMapper font_mapper;
  font_mapper.SetSystemFontInfo(std::make_unique<MockSystemFontInfo>());
  font_mapper.AddInstalledFont("old_provider_font", FX_Charset::kANSI);
  font_mapper.AddFontCacheEntry("cached_face", /*weight=*/400, /*italic=*/false,
                                FixedSizeDataVector<uint8_t>::Zeroed(1));
  font_mapper.AddTTCFontCacheEntry(
      /*ttc_size=*/1, /*checksum=*/1, FixedSizeDataVector<uint8_t>::Zeroed(1));
  ASSERT_EQ(1u, font_mapper.GetFaceSize());
  ASSERT_EQ(1u, font_mapper.FontCacheEntryCountForTesting());
  ASSERT_EQ(1u, font_mapper.TTCFontCacheEntryCountForTesting());

  font_mapper.SetSystemFontInfo(std::make_unique<MockSystemFontInfo>());

  EXPECT_EQ(0u, font_mapper.GetFaceSize());
  EXPECT_EQ(0u, font_mapper.FontCacheEntryCountForTesting());
  EXPECT_EQ(0u, font_mapper.TTCFontCacheEntryCountForTesting());
}

#ifdef PDF_ENABLE_XFA
TEST(CFXFontMapperTest, ProviderGenerationRejectsStaleFontIndex) {
  TestFontMapper font_mapper;
  font_mapper.SetSystemFontInfo(std::make_unique<MockSystemFontInfo>());
  font_mapper.AddInstalledFont("old face", FX_Charset::kANSI);
  const uint64_t old_generation = font_mapper.GetSystemFontInfoGeneration();
  ASSERT_TRUE(font_mapper.GetFaceNameForGeneration(0, old_generation));

  font_mapper.SetSystemFontInfo(std::make_unique<MockSystemFontInfo>());

  EXPECT_FALSE(font_mapper.GetFaceNameForGeneration(0, old_generation));
  EXPECT_FALSE(font_mapper.GetFontCacheEntryForIndex(0, old_generation,
                                                     /*retain_in_cache=*/true));
}
#endif

TEST(CFXFontMapperTest, ReplacingSystemFontInfoAllowsDestructorReentry) {
  TestFontMapper font_mapper;
  bool old_provider_destroyed = false;
  font_mapper.SetSystemFontInfo(
      std::make_unique<ReentrantDestructorSystemFontInfo>(
          &font_mapper, &old_provider_destroyed));

  font_mapper.SetSystemFontInfo(std::make_unique<MockSystemFontInfo>());

  EXPECT_TRUE(old_provider_destroyed);
}

TEST(CFXFontMapperTest, ClearingSystemFontInfoAllowsDestructorReentry) {
  TestFontMapper font_mapper;
  bool old_provider_destroyed = false;
  font_mapper.SetSystemFontInfo(
      std::make_unique<ReentrantDestructorSystemFontInfo>(
          &font_mapper, &old_provider_destroyed));

  font_mapper.ClearSystemFontInfo();

  EXPECT_TRUE(old_provider_destroyed);
}

TEST(CFXFontMapperTest, NestedReplacementKeepsNestedEnumerationPolicy) {
  TestFontMapper font_mapper;
  auto nested_provider = std::make_unique<MockSystemFontInfo>();
  MockSystemFontInfo* const nested_provider_ptr = nested_provider.get();
  EXPECT_CALL(*nested_provider_ptr, EnumFontList(&font_mapper)).Times(0);

  int replaced_provider_destruction_count = 0;
  font_mapper.SetSystemFontInfo(
      std::make_unique<ReplacingDestructorSystemFontInfo>(
          &font_mapper, std::move(nested_provider),
          /*replacement_skips_enumeration=*/true,
          &replaced_provider_destruction_count));

  font_mapper.SetSystemFontInfo(std::make_unique<MockSystemFontInfo>(),
                                /*skip_font_enumeration=*/false);

  EXPECT_EQ(1, replaced_provider_destruction_count);
  font_mapper.LoadInstalledFonts();
}

TEST(CFXFontMapperTest, DestructionRejectsProviderInstalledByRelease) {
  int first_provider_destruction_count = 0;
  int replacement_destruction_count = 0;
  {
    auto font_mapper = std::make_unique<TestFontMapper>();
    font_mapper->SetSystemFontInfo(
        std::make_unique<ReplacingDestructorSystemFontInfo>(
            font_mapper.get(),
            std::make_unique<CountingDestructorSystemFontInfo>(
                &replacement_destruction_count),
            /*replacement_skips_enumeration=*/false,
            &first_provider_destruction_count));
  }

  EXPECT_EQ(1, first_provider_destruction_count);
  EXPECT_EQ(1, replacement_destruction_count);
}

TEST(CFXFontMapperTest, InternalFacesFollowThreadingMode) {
  TestFontMapper font_mapper;
  CFX_SubstFont subst_font1;
  CFX_SubstFont subst_font2;
  RetainPtr<CFX_Face> face1 = font_mapper.UseInternalSubst(
      CFX_StandardFont::kHelvetica, /*weight=*/400, /*italic_angle=*/0,
      /*pitch_family=*/0, &subst_font1);
  RetainPtr<CFX_Face> face2 = font_mapper.UseInternalSubst(
      CFX_StandardFont::kHelvetica, /*weight=*/400, /*italic_angle=*/0,
      /*pitch_family=*/0, &subst_font2);
  ASSERT_TRUE(face1);
  EXPECT_EQ(face1, face2);

  uintptr_t other_thread_face1 = 0;
  uintptr_t other_thread_face2 = 0;
  std::thread other_thread([&] {
    CFX_SubstFont other_subst_font1;
    CFX_SubstFont other_subst_font2;
    other_thread_face1 = reinterpret_cast<uintptr_t>(
        font_mapper
            .UseInternalSubst(CFX_StandardFont::kHelvetica, /*weight=*/400,
                              /*italic_angle=*/0, /*pitch_family=*/0,
                              &other_subst_font1)
            .Get());
    other_thread_face2 = reinterpret_cast<uintptr_t>(
        font_mapper
            .UseInternalSubst(CFX_StandardFont::kHelvetica, /*weight=*/400,
                              /*italic_angle=*/0, /*pitch_family=*/0,
                              &other_subst_font2)
            .Get());
  });
  other_thread.join();

  ASSERT_NE(0u, other_thread_face1);
  EXPECT_EQ(other_thread_face1, other_thread_face2);
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  EXPECT_NE(reinterpret_cast<uintptr_t>(face1.Get()), other_thread_face1);
#else
  EXPECT_EQ(reinterpret_cast<uintptr_t>(face1.Get()), other_thread_face1);
#endif
}

TEST(CFXFontMapperTest, TrimThreadFontContextDropsFacesButKeepsLibrary) {
  CFX_ThreadFontContext::ResetForCurrentThread();
  RetainPtr<CFX_FTLibrary> library = GetThreadLocalFTLibrary();
  TestFontMapper font_mapper;
  CFX_SubstFont subst_font1;
  RetainPtr<CFX_Face> face1 = font_mapper.UseInternalSubst(
      CFX_StandardFont::kHelvetica, /*weight=*/400, /*italic_angle=*/0,
      /*pitch_family=*/0, &subst_font1);
  ASSERT_TRUE(face1);

  CFX_ThreadFontContext::TrimForCurrentThread();

  EXPECT_GT(face1->GetGlyphCount(), 0);
  EXPECT_EQ(library.Get(), GetThreadLocalFTLibrary().Get());
  CFX_SubstFont subst_font2;
  RetainPtr<CFX_Face> face2 = font_mapper.UseInternalSubst(
      CFX_StandardFont::kHelvetica, /*weight=*/400, /*italic_angle=*/0,
      /*pitch_family=*/0, &subst_font2);
  ASSERT_TRUE(face2);
  EXPECT_NE(face1.Get(), face2.Get());
}

#ifdef PDF_ENABLE_XFA
TEST_F(CFXFontMapperSystemFontInfoTest, FontCacheEntryForIndexIsReused) {
  const uint64_t generation = font_mapper().GetSystemFontInfoGeneration();
  {
    void* const kFontHandle = reinterpret_cast<void*>(12345);

    InSequence s;
    EXPECT_CALL(system_font_info(), MapFont).WillOnce(Return(kFontHandle));
    EXPECT_CALL(system_font_info(),
                GetFontData(kFontHandle, SystemFontInfoIface::kTableNone, _))
        .WillOnce(Return(2))
        .WillOnce(DoAll(WithArg<2>([](pdfium::span<uint8_t> buffer) {
                          buffer[0] = '0';
                          buffer[1] = '1';
                        }),
                        Return(2)));
    EXPECT_CALL(system_font_info(), DeleteFont(kFontHandle));
  }

  RetainPtr<CFX_FontMapper::FontCacheEntry> entry1 =
      font_mapper().GetFontCacheEntryForIndex(0, generation,
                                              /*retain_in_cache=*/true);
  ASSERT_TRUE(entry1);
  EXPECT_THAT(entry1->FontStream()->span(), ElementsAre('0', '1'));

  RetainPtr<CFX_FontMapper::FontCacheEntry> entry2 =
      font_mapper().GetFontCacheEntryForIndex(0, generation,
                                              /*retain_in_cache=*/true);
  EXPECT_EQ(entry1, entry2);
  EXPECT_EQ(1u, font_mapper().XFAFontCacheEntryCountForTesting());
}

#if !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
TEST_F(CFXFontMapperSystemFontInfoTest,
       QuietPointTrimReloadsXFAFontDataOnOtherThread) {
  const uint64_t generation = font_mapper().GetSystemFontInfoGeneration();
  void* const kFontHandle = reinterpret_cast<void*>(12345);
  std::string font_path = PathService::GetTestFilePath("fonts/ahem/Ahem.ttf");
  std::vector<uint8_t> bytes = GetFileContents(font_path.c_str());
  ASSERT_FALSE(bytes.empty());

  EXPECT_CALL(system_font_info(), MapFont)
      .Times(2)
      .WillRepeatedly(Return(kFontHandle));
  EXPECT_CALL(system_font_info(),
              GetFontData(kFontHandle, SystemFontInfoIface::kTableNone, _))
      .Times(4)
      .WillRepeatedly([&bytes](void* font_handle, uint32_t table,
                               pdfium::span<uint8_t> buffer) {
        EXPECT_EQ(SystemFontInfoIface::kTableNone, table);
        if (buffer.empty()) {
          return bytes.size();
        }
        EXPECT_EQ(bytes.size(), buffer.size());
        std::copy(bytes.begin(), bytes.end(), buffer.begin());
        return bytes.size();
      });
  EXPECT_CALL(system_font_info(), DeleteFont(kFontHandle)).Times(2);

  std::promise<void> first_load_complete;
  std::future<void> first_load_complete_future =
      first_load_complete.get_future();
  std::promise<void> resume_other_thread;
  std::future<void> resume_other_thread_future =
      resume_other_thread.get_future();
  std::thread other_thread([&] {
    RetainPtr<CFX_FontMapper::FontCacheEntry> first_entry =
        font_mapper().GetFontCacheEntryForIndex(0, generation,
                                                /*retain_in_cache=*/true);
    EXPECT_TRUE(first_entry);
    RetainPtr<CFX_Face> first_face;
    if (first_entry) {
      first_face = CFX_ThreadFontContext::Get().GetOrCreateFace(
          first_entry, first_entry->FontStream(), /*face_index=*/0);
    }
    EXPECT_TRUE(first_face);
    first_entry.Reset();
    first_face.Reset();

    first_load_complete.set_value();
    resume_other_thread_future.wait();

    EXPECT_TRUE(font_mapper().GetFontCacheEntryForIndex(
        0, generation, /*retain_in_cache=*/true));
  });

  EXPECT_EQ(std::future_status::ready,
            first_load_complete_future.wait_for(std::chrono::seconds(1)));
  CFX_ThreadFontContext::TrimExternalFacesAtQuietPoint();
  font_mapper().PurgeUnusedFontData();
  EXPECT_EQ(0u, font_mapper().XFAFontCacheEntryCountForTesting());
  resume_other_thread.set_value();
  other_thread.join();

  EXPECT_EQ(1u, font_mapper().XFAFontCacheEntryCountForTesting());
}
#endif  // !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)

TEST_F(CFXFontMapperSystemFontInfoTest, FontCacheEntryForIndexFailToMap) {
  const uint64_t generation = font_mapper().GetSystemFontInfoGeneration();
  EXPECT_CALL(system_font_info(), MapFont).WillOnce(Return(nullptr));

  EXPECT_FALSE(font_mapper().GetFontCacheEntryForIndex(
      0, generation, /*retain_in_cache=*/true));
}

TEST_F(CFXFontMapperSystemFontInfoTest,
       FontCacheEntryForIndexFailToGetDataSize) {
  const uint64_t generation = font_mapper().GetSystemFontInfoGeneration();
  {
    void* const kFontHandle = reinterpret_cast<void*>(12345);

    InSequence s;
    EXPECT_CALL(system_font_info(), MapFont).WillOnce(Return(kFontHandle));
    EXPECT_CALL(system_font_info(),
                GetFontData(kFontHandle, SystemFontInfoIface::kTableNone, _))
        .WillOnce(Return(0));
    EXPECT_CALL(system_font_info(), DeleteFont(kFontHandle));
  }

  EXPECT_FALSE(font_mapper().GetFontCacheEntryForIndex(
      0, generation, /*retain_in_cache=*/true));
}

TEST_F(CFXFontMapperSystemFontInfoTest, FontCacheEntryForIndexFailToGetData) {
  const uint64_t generation = font_mapper().GetSystemFontInfoGeneration();
  {
    void* const kFontHandle = reinterpret_cast<void*>(12345);

    InSequence s;
    EXPECT_CALL(system_font_info(), MapFont).WillOnce(Return(kFontHandle));
    EXPECT_CALL(system_font_info(),
                GetFontData(kFontHandle, SystemFontInfoIface::kTableNone, _))
        .WillOnce(Return(2))
        .WillOnce(Return(0));
    EXPECT_CALL(system_font_info(), DeleteFont(kFontHandle));
  }

  EXPECT_FALSE(font_mapper().GetFontCacheEntryForIndex(
      0, generation, /*retain_in_cache=*/true));
}

TEST_F(CFXFontMapperSystemFontInfoTest,
       TransientFontCacheEntryForIndexIsNotRetained) {
  const uint64_t generation = font_mapper().GetSystemFontInfoGeneration();
  void* const kFontHandle = reinterpret_cast<void*>(12345);

  EXPECT_CALL(system_font_info(), MapFont).WillOnce(Return(kFontHandle));
  EXPECT_CALL(system_font_info(),
              GetFontData(kFontHandle, SystemFontInfoIface::kTableNone, _))
      .WillOnce(Return(2))
      .WillOnce(DoAll(WithArg<2>([](pdfium::span<uint8_t> buffer) {
                        buffer[0] = '0';
                        buffer[1] = '1';
                      }),
                      Return(2)));
  EXPECT_CALL(system_font_info(), DeleteFont(kFontHandle));

  EXPECT_TRUE(font_mapper().GetFontCacheEntryForIndex(
      0, generation, /*retain_in_cache=*/false));
  EXPECT_EQ(0u, font_mapper().XFAFontCacheEntryCountForTesting());
}
#endif  // PDF_ENABLE_XFA

// Regression test for crbug.com/1372234 - should not crash.
TEST_F(CFXFontMapperSystemFontInfoTest, GetCachedTTCFaceFailToGetData) {
  void* const kFontHandle = reinterpret_cast<void*>(12345);
  static constexpr size_t kTtcSize = 1024;
  static constexpr size_t kDataSize = 2;

  {
    InSequence s;
    EXPECT_CALL(system_font_info(),
                GetFontData(kFontHandle, SystemFontInfoIface::kTableTTCF, _))
        .WillOnce(DoAll(WithArg<2>([&](pdfium::span<uint8_t> buffer) {
                          EXPECT_EQ(kTtcSize, buffer.size());
                          std::iota(buffer.begin(), buffer.end(), 0);
                        }),
                        Return(kTtcSize)));
    EXPECT_CALL(system_font_info(),
                GetFontData(kFontHandle, SystemFontInfoIface::kTableTTCF, _))
        .WillOnce(Return(0));
  }

  EXPECT_FALSE(
      font_mapper().GetCachedTTCFace(kFontHandle, kTtcSize, kDataSize));
}

// Regression test for crbug.com/1372234 - should not crash.
TEST_F(CFXFontMapperSystemFontInfoTest, GetCachedFaceFailToGetData) {
  void* const kFontHandle = reinterpret_cast<void*>(12345);
  static constexpr char kSubstName[] = "placeholder_font";
  static constexpr int kWeight = 400;
  static constexpr bool kItalic = false;
  static constexpr size_t kDataSize = 2;

  EXPECT_CALL(system_font_info(),
              GetFontData(kFontHandle, SystemFontInfoIface::kTableNone, _))
      .WillOnce(Return(0));

  EXPECT_FALSE(font_mapper().GetCachedFace(kFontHandle, kSubstName, kWeight,
                                           kItalic, kDataSize));
}

TEST_F(CFXFontMapperSystemFontInfoTest, CachedFaceMapIsBounded) {
  void* const kFontHandle = reinterpret_cast<void*>(12345);
  std::string font_path = PathService::GetTestFilePath("fonts/ahem/Ahem.ttf");
  std::vector<uint8_t> bytes = GetFileContents(font_path.c_str());
  ASSERT_FALSE(bytes.empty());

  EXPECT_CALL(system_font_info(),
              GetFontData(kFontHandle, SystemFontInfoIface::kTableNone, _))
      .Times(300)
      .WillRepeatedly([&bytes](void* font_handle, uint32_t table,
                               pdfium::span<uint8_t> buffer) {
        EXPECT_EQ(SystemFontInfoIface::kTableNone, table);
        EXPECT_EQ(bytes.size(), buffer.size());
        std::copy(bytes.begin(), bytes.end(), buffer.begin());
        return bytes.size();
      });

  std::vector<RetainPtr<CFX_Face>> faces;
  faces.reserve(300);
  for (int i = 0; i < 300; ++i) {
    RetainPtr<CFX_Face> face = font_mapper().GetCachedFace(
        kFontHandle, ByteString::Format("bounded_cache_%d", i),
        /*weight=*/400, /*is_italic=*/false, bytes.size());
    ASSERT_TRUE(face);
    faces.push_back(std::move(face));
  }

  EXPECT_TRUE(font_mapper().GetCachedFace(kFontHandle, "bounded_cache_0",
                                          /*weight=*/400,
                                          /*is_italic=*/false, bytes.size()));
  EXPECT_LE(font_mapper().FontCacheEntryCountForTesting(), 256u);
}

TEST_F(CFXFontMapperSystemFontInfoTest, CachedFacesFollowThreadingMode) {
  void* const kFontHandle = reinterpret_cast<void*>(12345);
  std::string font_path = PathService::GetTestFilePath("fonts/ahem/Ahem.ttf");
  std::vector<uint8_t> bytes = GetFileContents(font_path.c_str());
  ASSERT_FALSE(bytes.empty());

  EXPECT_CALL(system_font_info(),
              GetFontData(kFontHandle, SystemFontInfoIface::kTableNone, _))
      .WillOnce([&bytes](void* font_handle, uint32_t table,
                         pdfium::span<uint8_t> buffer) {
        std::copy(bytes.begin(), bytes.end(), buffer.begin());
        return bytes.size();
      });

  RetainPtr<CFX_Face> face1 =
      font_mapper().GetCachedFace(kFontHandle, "reused_face", /*weight=*/400,
                                  /*is_italic=*/false, bytes.size());
  RetainPtr<CFX_Face> face2 =
      font_mapper().GetCachedFace(kFontHandle, "reused_face", /*weight=*/400,
                                  /*is_italic=*/false, bytes.size());
  ASSERT_TRUE(face1);
  EXPECT_EQ(face1, face2);

  uintptr_t other_thread_face = 0;
  std::thread other_thread([&] {
    RetainPtr<CFX_Face> face =
        font_mapper().GetCachedFace(kFontHandle, "reused_face", /*weight=*/400,
                                    /*is_italic=*/false, bytes.size());
    other_thread_face = reinterpret_cast<uintptr_t>(face.Get());
  });
  other_thread.join();

  ASSERT_NE(0u, other_thread_face);
#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  EXPECT_NE(reinterpret_cast<uintptr_t>(face1.Get()), other_thread_face);
#else
  EXPECT_EQ(reinterpret_cast<uintptr_t>(face1.Get()), other_thread_face);
#endif
}

#if !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
TEST_F(CFXFontMapperSystemFontInfoTest, WorkerExitDoesNotRaceFontDataPurge) {
  void* const kFontHandle = reinterpret_cast<void*>(12345);
  std::string font_path = PathService::GetTestFilePath("fonts/ahem/Ahem.ttf");
  std::vector<uint8_t> bytes = GetFileContents(font_path.c_str());
  ASSERT_FALSE(bytes.empty());

  EXPECT_CALL(system_font_info(),
              GetFontData(kFontHandle, SystemFontInfoIface::kTableNone, _))
      .WillOnce([&bytes](void* font_handle, uint32_t table,
                         pdfium::span<uint8_t> buffer) {
        std::copy(bytes.begin(), bytes.end(), buffer.begin());
        return bytes.size();
      });

  std::promise<void> at_thread_exit;
  std::future<void> at_thread_exit_future = at_thread_exit.get_future();
  std::promise<void> purge_started;
  std::shared_future<void> purge_started_future =
      purge_started.get_future().share();
  std::thread worker([&] {
    RetainPtr<CFX_Face> face = font_mapper().GetCachedFace(
        kFontHandle, "worker_exit_race", /*weight=*/400,
        /*is_italic=*/false, bytes.size());
    EXPECT_TRUE(face);
    face.Reset();

    // Constructed after the font context, so this TLS object's destructor runs
    // first and aligns the old TLS context teardown with the purge below.
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wexit-time-destructors"
#endif
    thread_local FontContextExitBarrier exit_barrier(&at_thread_exit,
                                                     purge_started_future);
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
  });

  EXPECT_EQ(std::future_status::ready,
            at_thread_exit_future.wait_for(std::chrono::seconds(1)));
  RetainPtr<CFX_FontMapper::FontCacheEntry> retained_entry =
      font_mapper().GetFontCacheEntry("worker_exit_race", /*weight=*/400,
                                      /*italic=*/false);
  EXPECT_TRUE(retained_entry);

  purge_started.set_value();
  for (int i = 0; i < 10000; ++i) {
    font_mapper().PurgeUnusedFontData();
  }
  worker.join();

  CFX_ThreadFontContext::TrimExternalFacesForCurrentThread();
  retained_entry.Reset();
  font_mapper().PurgeUnusedFontData();
}
#endif

#if !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
TEST_F(CFXFontMapperSystemFontInfoTest,
       QuietPointTrimReloadsExternalFaceOnOtherThread) {
  void* const kFontHandle = reinterpret_cast<void*>(12345);
  std::string font_path = PathService::GetTestFilePath("fonts/ahem/Ahem.ttf");
  std::vector<uint8_t> bytes = GetFileContents(font_path.c_str());
  ASSERT_FALSE(bytes.empty());

  EXPECT_CALL(system_font_info(),
              GetFontData(kFontHandle, SystemFontInfoIface::kTableNone, _))
      .Times(2)
      .WillRepeatedly([&bytes](void* font_handle, uint32_t table,
                               pdfium::span<uint8_t> buffer) {
        std::copy(bytes.begin(), bytes.end(), buffer.begin());
        return bytes.size();
      });

  std::promise<void> first_load_complete;
  std::future<void> first_load_complete_future =
      first_load_complete.get_future();
  std::promise<void> resume_other_thread;
  std::future<void> resume_other_thread_future =
      resume_other_thread.get_future();
  std::thread other_thread([&] {
    RetainPtr<CFX_Face> first_face = font_mapper().GetCachedFace(
        kFontHandle, "cross_thread_trim", /*weight=*/400,
        /*is_italic=*/false, bytes.size());
    EXPECT_TRUE(first_face);
    first_face.Reset();
    first_load_complete.set_value();
    resume_other_thread_future.wait();

    EXPECT_TRUE(font_mapper().GetCachedFace(kFontHandle, "cross_thread_trim",
                                            /*weight=*/400,
                                            /*is_italic=*/false, bytes.size()));
  });

  EXPECT_EQ(std::future_status::ready,
            first_load_complete_future.wait_for(std::chrono::seconds(1)));
  CFX_ThreadFontContext::TrimExternalFacesAtQuietPoint();
  font_mapper().PurgeUnusedFontData();
  resume_other_thread.set_value();
  other_thread.join();
}
#endif

TEST_F(CFXFontMapperSystemFontInfoTest,
       TrimDropsExternalFaceButKeepsFontDataCache) {
  void* const kFontHandle = reinterpret_cast<void*>(12345);
  std::string font_path = PathService::GetTestFilePath("fonts/ahem/Ahem.ttf");
  std::vector<uint8_t> bytes = GetFileContents(font_path.c_str());
  ASSERT_FALSE(bytes.empty());

  EXPECT_CALL(system_font_info(),
              GetFontData(kFontHandle, SystemFontInfoIface::kTableNone, _))
      .WillOnce([&bytes](void* font_handle, uint32_t table,
                         pdfium::span<uint8_t> buffer) {
        std::copy(bytes.begin(), bytes.end(), buffer.begin());
        return bytes.size();
      });

  RetainPtr<CFX_Face> face1 =
      font_mapper().GetCachedFace(kFontHandle, "trimmed_face", /*weight=*/400,
                                  /*is_italic=*/false, bytes.size());
  ASSERT_TRUE(face1);
  ASSERT_EQ(1u, font_mapper().FontCacheEntryCountForTesting());

  CFX_ThreadFontContext::TrimForCurrentThread();

  EXPECT_GT(face1->GetGlyphCount(), 0);
  RetainPtr<CFX_Face> face2 =
      font_mapper().GetCachedFace(kFontHandle, "trimmed_face", /*weight=*/400,
                                  /*is_italic=*/false, bytes.size());
  ASSERT_TRUE(face2);
  EXPECT_NE(face1.Get(), face2.Get());
  EXPECT_EQ(1u, font_mapper().FontCacheEntryCountForTesting());
}

TEST_F(CFXFontMapperSystemFontInfoTest,
       PurgeDropsFontDataWithoutLiveExternalFaces) {
  void* const kFontHandle = reinterpret_cast<void*>(12345);
  std::string font_path = PathService::GetTestFilePath("fonts/ahem/Ahem.ttf");
  std::vector<uint8_t> bytes = GetFileContents(font_path.c_str());
  ASSERT_FALSE(bytes.empty());

  EXPECT_CALL(system_font_info(),
              GetFontData(kFontHandle, SystemFontInfoIface::kTableNone, _))
      .WillOnce([&bytes](void* font_handle, uint32_t table,
                         pdfium::span<uint8_t> buffer) {
        std::copy(bytes.begin(), bytes.end(), buffer.begin());
        return bytes.size();
      });

  RetainPtr<CFX_Face> face =
      font_mapper().GetCachedFace(kFontHandle, "purged_face", /*weight=*/400,
                                  /*is_italic=*/false, bytes.size());
  ASSERT_TRUE(face);
  ASSERT_EQ(1u, font_mapper().FontCacheEntryCountForTesting());

  face.Reset();
  CFX_ThreadFontContext::TrimExternalFacesForCurrentThread();
  font_mapper().PurgeUnusedFontData();

  EXPECT_EQ(0u, font_mapper().FontCacheEntryCountForTesting());
}

TEST_F(CFXFontMapperSystemFontInfoTest, SetSubstFontNameWhenGetFaceNameFails) {
  std::string font_path = PathService::GetThirdPartyFilePath(
      "NotoSansCJK/NotoSansSC-Regular.subset.otf");
  ASSERT_FALSE(font_path.empty());
  const std::vector<uint8_t> font_data = GetFileContents(font_path.c_str());
  ASSERT_FALSE(font_data.empty());

  static void* const kFontHandle = reinterpret_cast<void*>(12345);

  {
    InSequence s;
    EXPECT_CALL(system_font_info(), GetFaceName(kFontHandle, _))
        .WillOnce(Return(false));
    EXPECT_CALL(system_font_info(),
                GetFontData(kFontHandle, SystemFontInfoIface::kTableTTCF, _))
        .WillOnce(Return(0));
    EXPECT_CALL(system_font_info(),
                GetFontData(kFontHandle, SystemFontInfoIface::kTableNone, _))
        .WillOnce(DoAll(WithArg<2>([&](pdfium::span<uint8_t> buffer) {
                          EXPECT_TRUE(buffer.empty());
                        }),
                        Return(font_data.size())))
        .WillOnce(DoAll(WithArg<2>([&](pdfium::span<uint8_t> buffer) {
                          ASSERT_EQ(font_data.size(), buffer.size());
                          fxcrt::spancpy(buffer, pdfium::span(font_data));
                        }),
                        Return(font_data.size())));
    EXPECT_CALL(system_font_info(), DeleteFont(kFontHandle));
  }

  static constexpr char kSubstName[] = "placeholder_font";
  static constexpr int kWeight = 400;
  static constexpr bool kItalic = false;
  static constexpr int kItalicAngle = 0;
  static constexpr auto kCharset = FX_Charset::kANSI;

  CFX_SubstFont subst_font;
  EXPECT_TRUE(font_mapper().UseExternalSubst(kFontHandle, kSubstName, kWeight,
                                             kItalic, kItalicAngle, kCharset,
                                             &subst_font));
  EXPECT_EQ("Noto Sans SC Regular", subst_font.GetFamily());
}

TEST_F(CFXFontMapperSystemFontInfoTest,
       FindSubstFaceForRegularStandardFontWithBoldWeight) {
  std::string font_path = PathService::GetThirdPartyFilePath(
      "NotoSansCJK/NotoSansSC-Regular.subset.otf");
  ASSERT_FALSE(font_path.empty());
  const std::vector<uint8_t> font_data = GetFileContents(font_path.c_str());
  ASSERT_FALSE(font_data.empty());

  void* const kFontHandle = reinterpret_cast<void*>(12345);

  {
    static constexpr char kExpectedFamily[] = "Helvetica-Oblique";
    // TODO(crbug.com/500640684): Should be 400.
    static constexpr int kExpectedWeight = 700;
    static constexpr auto kExpectedCharset = FX_Charset::kANSI;
    static constexpr int kExpectedPitchFamily = 0;

    InSequence s;
    EXPECT_CALL(system_font_info(), EnumFontList(&font_mapper()));
    EXPECT_CALL(system_font_info(),
                MapFont(&font_mapper(), kExpectedWeight, /*bItalic=*/true,
                        kExpectedCharset, kExpectedPitchFamily,
                        ByteString(kExpectedFamily)))
        .WillOnce(Return(kFontHandle));
    EXPECT_CALL(system_font_info(), GetFaceName(kFontHandle, _))
        .WillOnce(Return(false));
    EXPECT_CALL(system_font_info(),
                GetFontData(kFontHandle, SystemFontInfoIface::kTableTTCF, _))
        .WillOnce(Return(0));
    EXPECT_CALL(system_font_info(),
                GetFontData(kFontHandle, SystemFontInfoIface::kTableNone, _))
        .WillOnce(DoAll(WithArg<2>([&](pdfium::span<uint8_t> buffer) {
                          EXPECT_TRUE(buffer.empty());
                        }),
                        Return(font_data.size())))
        .WillOnce(DoAll(WithArg<2>([&](pdfium::span<uint8_t> buffer) {
                          ASSERT_EQ(font_data.size(), buffer.size());
                          fxcrt::spancpy(buffer, pdfium::span(font_data));
                        }),
                        Return(font_data.size())));
    EXPECT_CALL(system_font_info(), DeleteFont(kFontHandle));
  }

  static constexpr char kFaceName[] = "Arial-ItalicMT";
  static constexpr int kBoldWeight = 700;
  static constexpr int kItalicAngle = 0;
  static constexpr auto kCodePage = FX_CodePage::kDefANSI;

  CFX_SubstFont subst_font;
  RetainPtr<CFX_Face> face = font_mapper().FindSubstFace(
      kFaceName,
      /*is_truetype=*/true,
      /*flags=*/kFontUseExternAttr,
      /*weight=*/kBoldWeight,
      /*italic_angle=*/kItalicAngle, kCodePage, &subst_font);
  EXPECT_TRUE(face);
  EXPECT_EQ("Noto Sans SC Regular", subst_font.GetFamily());
}

TEST(CFXFontMapperTest, LoadInstalledFontsWithEnumeration) {
  CFX_FontMapper font_mapper;
  auto system_font_info = std::make_unique<MockSystemFontInfo>();
  auto* mock_font_info = system_font_info.get();
  font_mapper.SetSystemFontInfo(std::move(system_font_info));

  // Default behavior: EnumFontList should be called
  EXPECT_CALL(*mock_font_info, EnumFontList(&font_mapper));
  CFX_FontMapper::InstalledFontLoadResult result =
      font_mapper.LoadInstalledFonts();
  EXPECT_EQ(CFX_FontMapper::InstalledFontLoadResult::Status::kComplete,
            result.status);
}

TEST(CFXFontMapperTest, LoadInstalledFontsSkipEnumeration) {
  CFX_FontMapper font_mapper;
  auto system_font_info = std::make_unique<MockSystemFontInfo>();
  auto* mock_font_info = system_font_info.get();
  font_mapper.SetSystemFontInfo(std::move(system_font_info),
                                /*skip_font_enumeration=*/true);

  // EnumFontList should NOT be called when skip_enumeration is enabled
  EXPECT_CALL(*mock_font_info, EnumFontList(_)).Times(0);
  CFX_FontMapper::InstalledFontLoadResult result =
      font_mapper.LoadInstalledFonts();
  EXPECT_EQ(CFX_FontMapper::InstalledFontLoadResult::Status::kComplete,
            result.status);
}

TEST(CFXFontMapperTest, LoadInstalledFontsCalledOnlyOnce) {
  CFX_FontMapper font_mapper;
  auto system_font_info = std::make_unique<MockSystemFontInfo>();
  auto* mock_font_info = system_font_info.get();
  font_mapper.SetSystemFontInfo(std::move(system_font_info));

  // EnumFontList should be called only once even if LoadInstalledFonts is
  // called multiple times
  EXPECT_CALL(*mock_font_info, EnumFontList(&font_mapper));
  EXPECT_EQ(CFX_FontMapper::InstalledFontLoadResult::Status::kComplete,
            font_mapper.LoadInstalledFonts().status);
  EXPECT_EQ(CFX_FontMapper::InstalledFontLoadResult::Status::kComplete,
            font_mapper.LoadInstalledFonts().status);
  EXPECT_EQ(CFX_FontMapper::InstalledFontLoadResult::Status::kComplete,
            font_mapper.LoadInstalledFonts().status);
}

TEST(CFXFontMapperTest, LoadInstalledFontsAllowsSystemFontInfoReentry) {
  CFX_FontMapper font_mapper;
  auto system_font_info = std::make_unique<MockSystemFontInfo>();
  auto* mock_font_info = system_font_info.get();
  font_mapper.SetSystemFontInfo(std::move(system_font_info));

  static void* const kFontHandle = reinterpret_cast<void*>(12345);
  const ByteString kLocalizedFontName(
      "\xc3\xa9"
      "font");

  {
    InSequence s;
    EXPECT_CALL(*mock_font_info, EnumFontList(&font_mapper))
        .WillOnce([&kLocalizedFontName](CFX_FontMapper* mapper) {
          mapper->AddInstalledFont(kLocalizedFontName, FX_Charset::kANSI);
        });
    EXPECT_CALL(*mock_font_info, GetFont(kLocalizedFontName))
        .WillOnce(Return(kFontHandle));
    EXPECT_CALL(*mock_font_info,
                GetFontData(kFontHandle, SystemFontInfoIface::kTableNAME, _))
        .WillOnce(Return(0));
    EXPECT_CALL(*mock_font_info, DeleteFont(kFontHandle));
  }

  EXPECT_EQ(CFX_FontMapper::InstalledFontLoadResult::Status::kComplete,
            font_mapper.LoadInstalledFonts().status);
  EXPECT_EQ(1u, font_mapper.GetFaceSize());
  EXPECT_EQ(kLocalizedFontName, font_mapper.GetFaceName(0));
}

TEST(CFXFontMapperTest, LoadInstalledFontsDoesNotWaitDuringReentry) {
  CFX_FontMapper font_mapper;
  auto system_font_info =
      std::make_unique<ReentrantLoadInstalledFontsSystemFontInfo>();
  ReentrantLoadInstalledFontsSystemFontInfo* const raw_system_font_info =
      system_font_info.get();
  font_mapper.SetSystemFontInfo(std::move(system_font_info));

  EXPECT_EQ(CFX_FontMapper::InstalledFontLoadResult::Status::kComplete,
            font_mapper.LoadInstalledFonts().status);
  EXPECT_EQ(CFX_FontMapper::InstalledFontLoadResult::Status::kWouldBlock,
            raw_system_font_info->reentrant_load_result().status);
  EXPECT_EQ(1u, font_mapper.GetFaceSize());
  EXPECT_EQ("Arial", font_mapper.GetFaceName(0));
}

TEST(CFXFontMapperTest, ReplacingProviderDuringEnumerationDiscardsOldResults) {
  CFX_FontMapper font_mapper;
  font_mapper.SetSystemFontInfo(
      std::make_unique<ReplacingEnumerationSystemFontInfo>(
          std::make_unique<ReentrantLoadInstalledFontsSystemFontInfo>()));

  CFX_FontMapper::InstalledFontLoadResult stale_result =
      font_mapper.LoadInstalledFonts();
  EXPECT_EQ(CFX_FontMapper::InstalledFontLoadResult::Status::kStale,
            stale_result.status);
  EXPECT_EQ(0u, font_mapper.GetFaceSize());

  CFX_FontMapper::InstalledFontLoadResult complete_result =
      font_mapper.LoadInstalledFonts();
  EXPECT_EQ(CFX_FontMapper::InstalledFontLoadResult::Status::kComplete,
            complete_result.status);
  EXPECT_EQ(stale_result.generation, complete_result.generation);
  ASSERT_EQ(1u, font_mapper.GetFaceSize());
  EXPECT_EQ("Arial", font_mapper.GetFaceName(0));
}

TEST(CFXFontMapperTest, MapFontReplacementKeepsHandleWithCreatingProvider) {
  CFX_FontMapper font_mapper;
  int delete_font_count = 0;
  auto replacement =
      std::make_unique<testing::StrictMock<MockSystemFontInfo>>();
  font_mapper.SetSystemFontInfo(
      std::make_unique<ReplacingMapFontSystemFontInfo>(std::move(replacement),
                                                       &delete_font_count),
      /*skip_font_enumeration=*/true);

  CFX_SubstFont subst_font;
  EXPECT_FALSE(font_mapper.FindSubstFace(
      "Arial", /*is_truetype=*/true, /*flags=*/kFontUseExternAttr,
      /*weight=*/400, /*italic_angle=*/0, FX_CodePage::kDefANSI, &subst_font));
  EXPECT_EQ(1, delete_font_count);
}

TEST(CFXFontMapperTest,
     LoadInstalledFontsDoesNotWaitDuringLegacyCallbackReentry) {
  TestFontMapper font_mapper;
  auto system_font_info = std::make_unique<MockSystemFontInfo>();
  auto* mock_font_info = system_font_info.get();
  font_mapper.SetSystemFontInfo(std::move(system_font_info));
  EXPECT_CALL(*mock_font_info, EnumFontList(&font_mapper));

  std::thread loading_thread;
  {
    ScopedLegacyEmbedderCallback callback_gate;
    loading_thread =
        std::thread([&font_mapper] { font_mapper.LoadInstalledFonts(); });
    const auto deadline =
        std::chrono::steady_clock::now() + std::chrono::seconds(1);
    while (!font_mapper.FontListLoadingForTesting() &&
           std::chrono::steady_clock::now() < deadline) {
      std::this_thread::yield();
    }

    // The loading thread is blocked on `callback_gate`. Reentry while the gate
    // is held must return instead of waiting for the loading thread.
    if (font_mapper.FontListLoadingForTesting()) {
      CFX_FontMapper::InstalledFontLoadResult reentrant_result =
          font_mapper.LoadInstalledFonts();
      EXPECT_EQ(CFX_FontMapper::InstalledFontLoadResult::Status::kWouldBlock,
                reentrant_result.status);
    } else {
      ADD_FAILURE() << "Timed out waiting for font enumeration to start";
    }
  }
  loading_thread.join();
}

TEST(CFXFontMapperTest, SystemFontInfoCallbacksAreSerialized) {
  TestFontMapper font_mapper;
  auto system_font_info = std::make_unique<ContendedSystemFontInfo>();
  auto* raw_system_font_info = system_font_info.get();
  font_mapper.SetSystemFontInfo(std::move(system_font_info));

  static void* const kFontHandle = reinterpret_cast<void*>(12345);
  std::atomic<bool> saw_unexpected_face{false};
  std::vector<std::thread> threads;
  for (int i = 0; i < 8; ++i) {
    threads.emplace_back([&font_mapper, &saw_unexpected_face] {
      for (int j = 0; j < 20; ++j) {
        if (font_mapper.GetCachedFace(kFontHandle, "dummy", 400,
                                      /*is_italic=*/false,
                                      /*data_size=*/1)) {
          saw_unexpected_face.store(true, std::memory_order_relaxed);
        }
      }
    });
  }
  for (std::thread& thread : threads) {
    thread.join();
  }

  EXPECT_FALSE(saw_unexpected_face.load(std::memory_order_relaxed));
  EXPECT_GT(raw_system_font_info->get_font_data_call_count(), 0);
  EXPECT_FALSE(raw_system_font_info->saw_overlapping_callback());
}
