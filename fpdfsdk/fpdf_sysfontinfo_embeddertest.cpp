// Copyright 2019 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "public/fpdf_sysfontinfo.h"

#include <algorithm>
#include <string>
#include <vector>

#include "build/build_config.h"
#include "core/fxcrt/compiler_specific.h"
#include "testing/embedder_test.h"
#include "testing/embedder_test_environment.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "testing/utils/file_util.h"
#include "testing/utils/path_service.h"

#ifdef PDF_ENABLE_XFA
#include "xfa/fgas/font/cfgas_fontmgr.h"
#include "xfa/fgas/font/cfgas_gefont.h"
#include "xfa/fgas/font/cfgas_gemodule.h"
#endif

namespace {

struct TrackingFontInfo {
  FPDF_SYSFONTINFO base;
  FPDF_SYSFONTINFO* wrapped_font_info;
  int* enum_fonts_call_count;
  int* map_font_call_count;
};

struct CachingFontInfo {
  FPDF_SYSFONTINFO base;
  std::vector<uint8_t> font_data;
  int buffer_read_count = 0;
};

struct ReentrantReleaseFontInfo {
  FPDF_SYSFONTINFO base;
  FPDF_SYSFONTINFO* replacement = nullptr;
  int release_count = 0;
};

struct CountingReleaseFontInfo {
  FPDF_SYSFONTINFO base;
  int release_count = 0;
};

extern "C" {

void TrackingEnumFonts(FPDF_SYSFONTINFO* sys_font_info, void* mapper) {
  auto* tracking_info = reinterpret_cast<TrackingFontInfo*>(sys_font_info);
  (*tracking_info->enum_fonts_call_count)++;
  if (tracking_info->wrapped_font_info &&
      tracking_info->wrapped_font_info->EnumFonts) {
    tracking_info->wrapped_font_info->EnumFonts(
        tracking_info->wrapped_font_info, mapper);
  }
}

void* TrackingMapFont(FPDF_SYSFONTINFO* sys_font_info,
                      int weight,
                      FPDF_BOOL italic,
                      int charset,
                      int pitch_family,
                      const char* face,
                      FPDF_BOOL* exact) {
  auto* tracking_info = reinterpret_cast<TrackingFontInfo*>(sys_font_info);
  (*tracking_info->map_font_call_count)++;
  if (tracking_info->wrapped_font_info &&
      tracking_info->wrapped_font_info->MapFont) {
    return tracking_info->wrapped_font_info->MapFont(
        tracking_info->wrapped_font_info, weight, italic, charset, pitch_family,
        face, exact);
  }
  return nullptr;
}

void* TrackingGetFont(FPDF_SYSFONTINFO* sys_font_info, const char* face) {
  auto* tracking_info = reinterpret_cast<TrackingFontInfo*>(sys_font_info);
  if (tracking_info->wrapped_font_info &&
      tracking_info->wrapped_font_info->GetFont) {
    return tracking_info->wrapped_font_info->GetFont(
        tracking_info->wrapped_font_info, face);
  }
  return nullptr;
}

unsigned long TrackingGetFontData(FPDF_SYSFONTINFO* sys_font_info,
                                  void* font,
                                  unsigned int table,
                                  unsigned char* buffer,
                                  unsigned long buf_size) {
  auto* tracking_info = reinterpret_cast<TrackingFontInfo*>(sys_font_info);
  if (tracking_info->wrapped_font_info &&
      tracking_info->wrapped_font_info->GetFontData) {
    return tracking_info->wrapped_font_info->GetFontData(
        tracking_info->wrapped_font_info, font, table, buffer, buf_size);
  }
  return 0;
}

unsigned long TrackingGetFaceName(FPDF_SYSFONTINFO* sys_font_info,
                                  void* font,
                                  char* buffer,
                                  unsigned long buf_size) {
  auto* tracking_info = reinterpret_cast<TrackingFontInfo*>(sys_font_info);
  if (tracking_info->wrapped_font_info &&
      tracking_info->wrapped_font_info->GetFaceName) {
    return tracking_info->wrapped_font_info->GetFaceName(
        tracking_info->wrapped_font_info, font, buffer, buf_size);
  }
  return 0;
}

int TrackingGetFontCharset(FPDF_SYSFONTINFO* sys_font_info, void* font) {
  auto* tracking_info = reinterpret_cast<TrackingFontInfo*>(sys_font_info);
  if (tracking_info->wrapped_font_info &&
      tracking_info->wrapped_font_info->GetFontCharset) {
    return tracking_info->wrapped_font_info->GetFontCharset(
        tracking_info->wrapped_font_info, font);
  }
  return 0;
}

void TrackingDeleteFont(FPDF_SYSFONTINFO* sys_font_info, void* font) {
  auto* tracking_info = reinterpret_cast<TrackingFontInfo*>(sys_font_info);
  if (tracking_info->wrapped_font_info &&
      tracking_info->wrapped_font_info->DeleteFont) {
    tracking_info->wrapped_font_info->DeleteFont(
        tracking_info->wrapped_font_info, font);
  }
}

void CachingEnumFonts(FPDF_SYSFONTINFO* sys_font_info, void* mapper) {
  FPDF_AddInstalledFont(mapper, "Ahem", FXFONT_ANSI_CHARSET);
}

void* CachingMapFont(FPDF_SYSFONTINFO* sys_font_info,
                     int weight,
                     FPDF_BOOL italic,
                     int charset,
                     int pitch_family,
                     const char* face,
                     FPDF_BOOL* exact) {
  return sys_font_info;
}

void* CachingGetFont(FPDF_SYSFONTINFO* sys_font_info, const char* face) {
  return sys_font_info;
}

unsigned long CachingGetFontData(FPDF_SYSFONTINFO* sys_font_info,
                                 void* font,
                                 unsigned int table,
                                 unsigned char* buffer,
                                 unsigned long buf_size) {
  auto* caching_info = reinterpret_cast<CachingFontInfo*>(sys_font_info);
  if (table != 0) {
    return 0;
  }
  const unsigned long required_size =
      static_cast<unsigned long>(caching_info->font_data.size());
  if (!buffer || buf_size < required_size) {
    return required_size;
  }
  std::copy(caching_info->font_data.begin(), caching_info->font_data.end(),
            buffer);
  ++caching_info->buffer_read_count;
  return required_size;
}

unsigned long CachingGetFaceName(FPDF_SYSFONTINFO* sys_font_info,
                                 void* font,
                                 char* buffer,
                                 unsigned long buf_size) {
  return 0;
}

int CachingGetFontCharset(FPDF_SYSFONTINFO* sys_font_info, void* font) {
  return FXFONT_ANSI_CHARSET;
}

void CachingDeleteFont(FPDF_SYSFONTINFO* sys_font_info, void* font) {}

void FakeRelease(FPDF_SYSFONTINFO* sys_font_info) {}
void FakeEnumFonts(FPDF_SYSFONTINFO* sys_font_info, void* mapper) {}

void* FakeMapFont(FPDF_SYSFONTINFO* sys_font_info,
                  int weight,
                  FPDF_BOOL italic,
                  int charset,
                  int pitch_family,
                  const char* face,
                  FPDF_BOOL* exact) {
  // Any non-null return will do.
  return sys_font_info;
}

void* FakeGetFont(FPDF_SYSFONTINFO* sys_font_info, const char* face) {
  // Any non-null return will do.
  return sys_font_info;
}

unsigned long FakeGetFontData(FPDF_SYSFONTINFO* sys_font_info,
                              void* font,
                              unsigned int table,
                              unsigned char* buffer,
                              unsigned long buf_size) {
  return 0;
}

unsigned long FakeGetFaceName(FPDF_SYSFONTINFO* sys_font_info,
                              void* font,
                              char* buffer,
                              unsigned long buf_size) {
  return 0;
}

int FakeGetFontCharset(FPDF_SYSFONTINFO* sys_font_info, void* font) {
  return 1;
}

void FakeDeleteFont(FPDF_SYSFONTINFO* sys_font_info, void* font) {}

void ReentrantRelease(FPDF_SYSFONTINFO* sys_font_info) {
  auto* reentrant_info =
      reinterpret_cast<ReentrantReleaseFontInfo*>(sys_font_info);
  ++reentrant_info->release_count;
  FPDF_SYSFONTINFO* replacement = reentrant_info->replacement;
  reentrant_info->replacement = nullptr;
  if (replacement) {
    FPDF_SetSystemFontInfo(replacement);
  }
}

void CountingRelease(FPDF_SYSFONTINFO* sys_font_info) {
  auto* counting_info =
      reinterpret_cast<CountingReleaseFontInfo*>(sys_font_info);
  ++counting_info->release_count;
}

}  // extern "C"

void InitializeFakeFontInfo(FPDF_SYSFONTINFO* font_info, int version) {
  *font_info = {};
  font_info->version = version;
  font_info->Release = FakeRelease;
  font_info->EnumFonts = FakeEnumFonts;
  font_info->MapFont = FakeMapFont;
  font_info->GetFont = FakeGetFont;
  font_info->GetFontData = FakeGetFontData;
  font_info->GetFaceName = FakeGetFaceName;
  font_info->GetFontCharset = FakeGetFontCharset;
  font_info->DeleteFont = FakeDeleteFont;
}

class FPDFUnavailableSysFontInfoEmbedderTest : public EmbedderTest {
 public:
  FPDFUnavailableSysFontInfoEmbedderTest() = default;
  ~FPDFUnavailableSysFontInfoEmbedderTest() override = default;

  void SetUp() override {
    EmbedderTest::SetUp();
    font_info_.version = 1;
    font_info_.Release = FakeRelease;
    font_info_.EnumFonts = FakeEnumFonts;
    font_info_.MapFont = FakeMapFont;
    font_info_.GetFont = FakeGetFont;
    font_info_.GetFontData = FakeGetFontData;
    font_info_.GetFaceName = FakeGetFaceName;
    font_info_.GetFontCharset = FakeGetFontCharset;
    font_info_.DeleteFont = FakeDeleteFont;
    FPDF_SetSystemFontInfo(&font_info_);
  }

  void TearDown() override {
    FPDF_SetSystemFontInfo(nullptr);
    EmbedderTest::TearDown();

    // Restore the platform default provider for later embedder tests.
    EmbedderTestEnvironment::GetInstance()->TearDown();
    EmbedderTestEnvironment::GetInstance()->SetUp();
  }

  FPDF_SYSFONTINFO font_info_;
};

class FPDFSysFontInfoEmbedderTest : public EmbedderTest {
 public:
  FPDFSysFontInfoEmbedderTest() = default;
  ~FPDFSysFontInfoEmbedderTest() override = default;

  void SetUp() override {
    EmbedderTest::SetUp();
    font_info_ = FPDF_GetDefaultSystemFontInfo();
    ASSERT_TRUE(font_info_);
    FPDF_SetSystemFontInfo(font_info_);
  }

  void TearDown() override {
    EmbedderTest::TearDown();

    // After releasing `font_info_` from PDFium, it is safe to free it.
    FPDF_SetSystemFontInfo(nullptr);
    FPDF_FreeDefaultSystemFontInfo(font_info_);

    // Restore the platform default provider for later embedder tests.
    EmbedderTestEnvironment::GetInstance()->TearDown();

    EmbedderTestEnvironment::GetInstance()->SetUp();
  }

  FPDF_SYSFONTINFO* font_info_;
};

class FPDFVersion1Versus2ComparisonTest : public EmbedderTest {
 public:
  FPDFVersion1Versus2ComparisonTest() = default;
  ~FPDFVersion1Versus2ComparisonTest() override = default;

  void SetupVersion(int version) {
    EmbedderTestEnvironment::GetInstance()->TearDown();
    EmbedderTestEnvironment::GetInstance()->SetUp();

    enum_fonts_call_count_ = 0;
    map_font_call_count_ = 0;

    wrapped_font_info_ = FPDF_GetDefaultSystemFontInfo();
    ASSERT_TRUE(wrapped_font_info_);

    tracking_font_info_.base.version = version;
    tracking_font_info_.base.Release = nullptr;
    tracking_font_info_.base.EnumFonts = TrackingEnumFonts;
    tracking_font_info_.base.MapFont = TrackingMapFont;
    tracking_font_info_.base.GetFont = TrackingGetFont;
    tracking_font_info_.base.GetFontData = TrackingGetFontData;
    tracking_font_info_.base.GetFaceName = TrackingGetFaceName;
    tracking_font_info_.base.GetFontCharset = TrackingGetFontCharset;
    tracking_font_info_.base.DeleteFont = TrackingDeleteFont;
    tracking_font_info_.wrapped_font_info = wrapped_font_info_;
    tracking_font_info_.enum_fonts_call_count = &enum_fonts_call_count_;
    tracking_font_info_.map_font_call_count = &map_font_call_count_;

    FPDF_SetSystemFontInfo(&tracking_font_info_.base);
  }

  void SetupNestedReplacement(int nested_version, int outer_version) {
    enum_fonts_call_count_ = 0;
    map_font_call_count_ = 0;

    wrapped_font_info_ = FPDF_GetDefaultSystemFontInfo();
    ASSERT_TRUE(wrapped_font_info_);

    tracking_font_info_.base.version = nested_version;
    tracking_font_info_.base.Release = nullptr;
    tracking_font_info_.base.EnumFonts = TrackingEnumFonts;
    tracking_font_info_.base.MapFont = TrackingMapFont;
    tracking_font_info_.base.GetFont = TrackingGetFont;
    tracking_font_info_.base.GetFontData = TrackingGetFontData;
    tracking_font_info_.base.GetFaceName = TrackingGetFaceName;
    tracking_font_info_.base.GetFontCharset = TrackingGetFontCharset;
    tracking_font_info_.base.DeleteFont = TrackingDeleteFont;
    tracking_font_info_.wrapped_font_info = wrapped_font_info_;
    tracking_font_info_.enum_fonts_call_count = &enum_fonts_call_count_;
    tracking_font_info_.map_font_call_count = &map_font_call_count_;

    ReentrantReleaseFontInfo reentrant_info = {};
    InitializeFakeFontInfo(&reentrant_info.base, /*version=*/1);
    reentrant_info.base.Release = ReentrantRelease;
    reentrant_info.replacement = &tracking_font_info_.base;

    FPDF_SYSFONTINFO outer_info = {};
    InitializeFakeFontInfo(&outer_info, outer_version);

    FPDF_SetSystemFontInfo(&reentrant_info.base);
    FPDF_SetSystemFontInfo(&outer_info);
    EXPECT_EQ(1, reentrant_info.release_count);
  }

  void TearDown() override {
    if (wrapped_font_info_) {
      FPDF_SetSystemFontInfo(nullptr);
      if (wrapped_font_info_->Release) {
        wrapped_font_info_->Release(wrapped_font_info_);
      }
      FPDF_FreeDefaultSystemFontInfo(wrapped_font_info_);
      wrapped_font_info_ = nullptr;
    }
    EmbedderTest::TearDown();

    // Restore the platform default provider for later embedder tests.
    EmbedderTestEnvironment::GetInstance()->TearDown();
    EmbedderTestEnvironment::GetInstance()->SetUp();
  }

  int enum_fonts_call_count_ = 0;
  int map_font_call_count_ = 0;
  FPDF_SYSFONTINFO* wrapped_font_info_ = nullptr;
  TrackingFontInfo tracking_font_info_ = {};
};

class FPDFSystemFontInfoShutdownEmbedderTest : public EmbedderTest {
 public:
  void TearDown() override {
    FPDF_SetSystemFontInfo(nullptr);
    EmbedderTest::TearDown();

    EmbedderTestEnvironment::GetInstance()->TearDown();
    EmbedderTestEnvironment::GetInstance()->SetUp();
  }
};

class FPDFFontCacheLifetimeEmbedderTest : public EmbedderTest {
 public:
  FPDFFontCacheLifetimeEmbedderTest() = default;
  ~FPDFFontCacheLifetimeEmbedderTest() override = default;

  void SetUp() override {
    EmbedderTest::SetUp();
    const std::string font_path =
        PathService::GetTestFilePath("fonts/ahem/Ahem.ttf");
    font_info_.font_data = GetFileContents(font_path.c_str());
    ASSERT_FALSE(font_info_.font_data.empty());

    font_info_.base.version = 2;
    font_info_.base.EnumFonts = CachingEnumFonts;
    font_info_.base.MapFont = CachingMapFont;
    font_info_.base.GetFont = CachingGetFont;
    font_info_.base.GetFontData = CachingGetFontData;
    font_info_.base.GetFaceName = CachingGetFaceName;
    font_info_.base.GetFontCharset = CachingGetFontCharset;
    font_info_.base.DeleteFont = CachingDeleteFont;
    FPDF_SetSystemFontInfo(&font_info_.base);
  }

  void TearDown() override {
    FPDF_SetSystemFontInfo(nullptr);
    EmbedderTest::TearDown();

    // Restore the platform default provider for later embedder tests.
    EmbedderTestEnvironment::GetInstance()->TearDown();
    EmbedderTestEnvironment::GetInstance()->SetUp();
  }

  bool RenderAndCloseDocument() {
    if (!OpenDocument("hello_world.pdf")) {
      return false;
    }
    bool rendered = false;
    {
      ScopedPage page = LoadScopedPage(0);
      if (page) {
        ScopedFPDFBitmap bitmap = RenderPage(page.get());
        rendered = !!bitmap;
      }
    }
    CloseDocument();
    return rendered;
  }

  CachingFontInfo font_info_ = {};
};

}  // namespace

TEST_F(FPDFVersion1Versus2ComparisonTest, Version1CallsEnumFonts) {
  SetupVersion(1);

  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  FPDF_PAGE page = LoadPage(0);
  ASSERT_TRUE(page);
  ScopedFPDFBitmap bitmap = RenderPage(page);
  ASSERT_TRUE(bitmap);
  UnloadPage(page);

  // Version 1 should call EnumFonts at least once.
  EXPECT_GT(enum_fonts_call_count_, 0);
}

#if defined(PDF_ENABLE_XFA) && !BUILDFLAG(IS_WIN)
TEST_F(FPDFFontCacheLifetimeEmbedderTest,
       RemovingProviderClearsXFAFontGeneration) {
  font_info_.base.version = 1;
  FPDF_SetSystemFontInfo(&font_info_.base);
  CFGAS_FontMgr* font_mgr = CFGAS_GEModule::Get()->GetFontMgr();
  ASSERT_TRUE(font_mgr->GetFontByUnicode(L'A', /*dwFontStyles=*/0, L"Ahem"));

  FPDF_SetSystemFontInfo(nullptr);

  EXPECT_FALSE(font_mgr->GetFontByUnicode(L'A', /*dwFontStyles=*/0, L"Ahem"));
}
#endif

TEST_F(FPDFVersion1Versus2ComparisonTest, Version2SkipsEnumFonts) {
  SetupVersion(2);

  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  FPDF_PAGE page = LoadPage(0);
  ASSERT_TRUE(page);
  ScopedFPDFBitmap bitmap = RenderPage(page);
  ASSERT_TRUE(bitmap);
  UnloadPage(page);

  // Version 2 should NOT call EnumFonts but should call MapFont.
  EXPECT_EQ(enum_fonts_call_count_, 0);
  EXPECT_GT(map_font_call_count_, 0);
}

TEST_F(FPDFVersion1Versus2ComparisonTest,
       NestedReplacementPreservesVersion2Policy) {
  SetupNestedReplacement(/*nested_version=*/2, /*outer_version=*/1);

  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  ScopedFPDFBitmap bitmap = RenderPage(page.get());
  ASSERT_TRUE(bitmap);

  EXPECT_EQ(0, enum_fonts_call_count_);
  EXPECT_GT(map_font_call_count_, 0);
}

TEST_F(FPDFVersion1Versus2ComparisonTest,
       NestedReplacementPreservesVersion1Policy) {
  SetupNestedReplacement(/*nested_version=*/1, /*outer_version=*/2);

  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  ScopedFPDFBitmap bitmap = RenderPage(page.get());
  ASSERT_TRUE(bitmap);

  EXPECT_GT(enum_fonts_call_count_, 0);
}

TEST_F(FPDFSystemFontInfoShutdownEmbedderTest,
       ReleaseCannotInstallProviderDuringLibraryDestroy) {
  CountingReleaseFontInfo replacement_info = {};
  InitializeFakeFontInfo(&replacement_info.base, /*version=*/1);
  replacement_info.base.Release = CountingRelease;

  ReentrantReleaseFontInfo reentrant_info = {};
  InitializeFakeFontInfo(&reentrant_info.base, /*version=*/1);
  reentrant_info.base.Release = ReentrantRelease;
  reentrant_info.replacement = &replacement_info.base;
  FPDF_SetSystemFontInfo(&reentrant_info.base);

  FPDF_DestroyLibrary();
  const int reentrant_release_count = reentrant_info.release_count;
  const int rejected_replacement_release_count = replacement_info.release_count;

  EmbedderTestEnvironment::GetInstance()->TearDown();
  EmbedderTestEnvironment::GetInstance()->SetUp();

  EXPECT_EQ(1, reentrant_release_count);
  EXPECT_EQ(0, rejected_replacement_release_count);

  FPDF_SetSystemFontInfo(&replacement_info.base);
  FPDF_SetSystemFontInfo(nullptr);
  EXPECT_EQ(1, replacement_info.release_count);
}

#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
TEST_F(FPDFFontCacheLifetimeEmbedderTest,
       CloseDocumentKeepsThreadFontCacheWarm) {
  ASSERT_TRUE(RenderAndCloseDocument());
  const int first_render_reads = font_info_.buffer_read_count;
  ASSERT_GT(first_render_reads, 0);

  ASSERT_TRUE(RenderAndCloseDocument());
  EXPECT_EQ(first_render_reads, font_info_.buffer_read_count);
}
#else
TEST_F(FPDFFontCacheLifetimeEmbedderTest,
       CloseDocumentDropsReusableExternalFontData) {
  ASSERT_TRUE(RenderAndCloseDocument());
  const int first_render_reads = font_info_.buffer_read_count;
  ASSERT_GT(first_render_reads, 0);

  ASSERT_TRUE(RenderAndCloseDocument());
  EXPECT_GT(font_info_.buffer_read_count, first_render_reads);
}
#endif

TEST_F(FPDFUnavailableSysFontInfoEmbedderTest, Bug972518) {
  ASSERT_TRUE(OpenDocument("bug_972518.pdf"));
  ASSERT_EQ(1, FPDF_GetPageCount(document()));

  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
}

TEST_F(FPDFSysFontInfoEmbedderTest, DefaultSystemFontInfo) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  ASSERT_EQ(1, FPDF_GetPageCount(document()));

  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);

  {
    // Not checking the rendering because it will depend on the fonts installed.
    ScopedFPDFBitmap bitmap = RenderPage(page.get());
    ASSERT_EQ(200, FPDFBitmap_GetWidth(bitmap.get()));
    ASSERT_EQ(200, FPDFBitmap_GetHeight(bitmap.get()));
  }
}

TEST_F(FPDFSysFontInfoEmbedderTest, DefaultTTFMap) {
  static constexpr int kExpectedCharsets[] = {
      FXFONT_ANSI_CHARSET,        FXFONT_SHIFTJIS_CHARSET,
      FXFONT_HANGEUL_CHARSET,     FXFONT_GB2312_CHARSET,
      FXFONT_CHINESEBIG5_CHARSET, FXFONT_ARABIC_CHARSET,
      FXFONT_CYRILLIC_CHARSET,    FXFONT_EASTERNEUROPEAN_CHARSET,
  };
  std::vector<int> charsets;

  const FPDF_CharsetFontMap* cfmap = FPDF_GetDefaultTTFMap();
  ASSERT_TRUE(cfmap);

  // Stop at either end mark.
  while (cfmap->charset != -1 && cfmap->fontname) {
    charsets.push_back(cfmap->charset);
    // SAFETY: requires FPDF_GetDefaultTTFMap() to provide a sentinel.
    UNSAFE_BUFFERS(++cfmap);
  }

  // Confirm end marks only occur as a pair.
  EXPECT_EQ(cfmap->charset, -1);
  EXPECT_EQ(cfmap->fontname, nullptr);

  EXPECT_THAT(charsets, testing::UnorderedElementsAreArray(kExpectedCharsets));
}

TEST_F(FPDFSysFontInfoEmbedderTest, DefaultTTFMapCountAndEntries) {
  static constexpr int kExpectedCharsets[] = {
      FXFONT_ANSI_CHARSET,
      FXFONT_GB2312_CHARSET,
      FXFONT_CHINESEBIG5_CHARSET,
      FXFONT_SHIFTJIS_CHARSET,
      FXFONT_HANGEUL_CHARSET,
      FXFONT_CYRILLIC_CHARSET,
      FXFONT_EASTERNEUROPEAN_CHARSET,
      FXFONT_ARABIC_CHARSET,
  };
  static const std::string kExpectedFontNames[] = {
      "Helvetica", "SimSun", "MingLiU", "MS Gothic", "Batang", "Arial",
#if BUILDFLAG(IS_WIN)
      "Tahoma",
#else
      "Arial",
#endif
      "Arial",
  };
  std::vector<int> charsets;
  std::vector<const char*> font_names;

  const size_t count = FPDF_GetDefaultTTFMapCount();
  for (size_t i = 0; i < count; ++i) {
    const FPDF_CharsetFontMap* entry = FPDF_GetDefaultTTFMapEntry(i);
    ASSERT_TRUE(entry);
    charsets.push_back(entry->charset);
    font_names.push_back(entry->fontname);
  }

  EXPECT_THAT(charsets, testing::ElementsAreArray(kExpectedCharsets));
  EXPECT_THAT(font_names, testing::ElementsAreArray(kExpectedFontNames));

  // Test out of bound indices.
  EXPECT_FALSE(FPDF_GetDefaultTTFMapEntry(count));
  EXPECT_FALSE(FPDF_GetDefaultTTFMapEntry(9999));
}
