// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "xfa/fgas/font/cfgas_fontmgr.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <thread>
#include <utility>
#include <vector>

#include "build/build_config.h"
#include "core/fxcrt/fx_codepage.h"
#include "core/fxcrt/observed_ptr.h"
#include "core/fxcrt/scoped_legacy_embedder_callback.h"
#include "core/fxge/cfx_font.h"
#include "core/fxge/cfx_standardfont.h"
#include "core/fxge/systemfontinfo_iface.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "xfa/fgas/font/cfgas_gefont.h"

namespace {

RetainPtr<CFGAS_GEFont> LoadTestFont() {
  return CFGAS_GEFont::LoadFont(L"Arimo Bold", 0, FX_CodePage::kDefANSI);
}

#if !BUILDFLAG(IS_WIN)
class CompleteEpochSystemFontInfo final : public SystemFontInfoIface {
 public:
  CompleteEpochSystemFontInfo(ByteString face_name, int* enumeration_count)
      : face_name_(std::move(face_name)),
        enumeration_count_(enumeration_count),
        font_data_(
            CFX_StandardFont::GetFontData(CFX_StandardFont::kHelvetica)) {}

  void EnumFontList(CFX_FontMapper* mapper) override {
    ++*enumeration_count_;
    mapper->AddInstalledFont(face_name_, FX_Charset::kANSI);
  }

  void* MapFont(CFX_FontMapper* mapper,
                int weight,
                bool is_italic,
                FX_Charset charset,
                int pitch_family,
                const ByteString& face) override {
    return face == face_name_ ? this : nullptr;
  }

  void* GetFont(const ByteString& face) override {
    return face == face_name_ ? this : nullptr;
  }

  size_t GetFontData(void* font_handle,
                     uint32_t table,
                     pdfium::span<uint8_t> buffer) override {
    if (font_handle != this || table != SystemFontInfoIface::kTableNone) {
      return 0;
    }
    if (buffer.empty()) {
      return font_data_.size();
    }
    if (buffer.size() != font_data_.size()) {
      return 0;
    }
    std::copy(font_data_.begin(), font_data_.end(), buffer.begin());
    return font_data_.size();
  }

  bool GetFaceName(void* font_handle, ByteString* name) override {
    return false;
  }

  bool GetFontCharset(void* font_handle, FX_Charset* charset) override {
    return false;
  }

  void DeleteFont(void* font_handle) override {}

 private:
  const ByteString face_name_;
  UnownedPtr<int> const enumeration_count_;
  const pdfium::span<const uint8_t> font_data_;
};

class ReplacingEpochSystemFontInfo final : public SystemFontInfoIface {
 public:
  ReplacingEpochSystemFontInfo(CFGAS_FontMgr* font_mgr,
                               int* old_enumeration_count,
                               int* new_enumeration_count,
                               bool* nested_refresh_result)
      : font_mgr_(font_mgr),
        old_enumeration_count_(old_enumeration_count),
        new_enumeration_count_(new_enumeration_count),
        nested_refresh_result_(nested_refresh_result) {}

  void EnumFontList(CFX_FontMapper* mapper) override {
    ++*old_enumeration_count_;
    mapper->AddInstalledFont("OldProvider", FX_Charset::kANSI);
    mapper->SetSystemFontInfo(std::make_unique<CompleteEpochSystemFontInfo>(
        "ReplacementProvider", new_enumeration_count_.get()));
    *nested_refresh_result_ = font_mgr_->EnumFonts();
    mapper->AddInstalledFont("StaleProviderResult", FX_Charset::kANSI);
  }

  void* MapFont(CFX_FontMapper* mapper,
                int weight,
                bool is_italic,
                FX_Charset charset,
                int pitch_family,
                const ByteString& face) override {
    return nullptr;
  }

  void* GetFont(const ByteString& face) override { return nullptr; }

  size_t GetFontData(void* font_handle,
                     uint32_t table,
                     pdfium::span<uint8_t> buffer) override {
    return 0;
  }

  bool GetFaceName(void* font_handle, ByteString* name) override {
    return false;
  }

  bool GetFontCharset(void* font_handle, FX_Charset* charset) override {
    return false;
  }

  void DeleteFont(void* font_handle) override {}

 private:
  UnownedPtr<CFGAS_FontMgr> const font_mgr_;
  UnownedPtr<int> const old_enumeration_count_;
  UnownedPtr<int> const new_enumeration_count_;
  UnownedPtr<bool> const nested_refresh_result_;
};
#endif  // !BUILDFLAG(IS_WIN)

}  // namespace

TEST(CFGASFontMgr, LoadFontReusesFaceOnCurrentThread) {
  RetainPtr<CFGAS_GEFont> font1 = LoadTestFont();
  ASSERT_TRUE(font1);
  ASSERT_TRUE(font1->GetDevFont());
  RetainPtr<CFX_Face> face1 = font1->GetDevFont()->GetFace();
  ASSERT_TRUE(face1);
  ObservedPtr<CFX_Face> observed_face(face1.Get());
  font1.Reset();
  face1.Reset();
  ASSERT_TRUE(observed_face);

  RetainPtr<CFGAS_GEFont> font2 = LoadTestFont();
  ASSERT_TRUE(font2);
  ASSERT_TRUE(font2->GetDevFont());
  RetainPtr<CFX_Face> face2 = font2->GetDevFont()->GetFace();
  ASSERT_TRUE(face2);
  EXPECT_EQ(observed_face.Get(), face2.Get());
}

#if defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
TEST(CFGASFontMgr, ConcurrentIndependentFontQueries) {
  RetainPtr<CFGAS_GEFont> probe_font =
      CFGAS_GEFont::LoadFont(L"Arimo Bold", 0, FX_CodePage::kDefANSI);
  ASSERT_TRUE(probe_font);

  static constexpr int kThreadCount = 8;
  static constexpr int kIterations = 50;
  std::atomic<int> ready_threads = 0;
  std::atomic<bool> start = false;
  std::array<bool, kThreadCount> failures = {};
  std::vector<std::thread> threads;
  threads.reserve(kThreadCount);

  for (int i = 0; i < kThreadCount; ++i) {
    threads.emplace_back([&ready_threads, &start, &failures, i]() {
      ready_threads.fetch_add(1, std::memory_order_release);
      while (!start.load(std::memory_order_acquire)) {
        std::this_thread::yield();
      }

      for (int j = 0; j < kIterations; ++j) {
        RetainPtr<CFGAS_GEFont> font = LoadTestFont();
        if (!font) {
          failures[i] = true;
          return;
        }
        if (!font->GetCharWidth(L'A').has_value() ||
            !font->GetCharBBox(L'A').has_value() ||
            font->GetGlyphIndex(L'A') <= 0) {
          failures[i] = true;
          return;
        }
      }
    });
  }

  while (ready_threads.load(std::memory_order_acquire) != kThreadCount) {
    std::this_thread::yield();
  }
  start.store(true, std::memory_order_release);

  for (std::thread& thread : threads) {
    thread.join();
  }
  for (bool failure : failures) {
    EXPECT_FALSE(failure);
  }
}
#endif  // PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS

#if !BUILDFLAG(IS_WIN)
TEST(CFGASFontMgr, LazyEnumeration) {
  CFGAS_FontMgr font_mgr;

  // Fonts should not be enumerated until explicitly requested. This allows
  // embedders to configure the font mapper before any enumeration occurs.
  EXPECT_FALSE(font_mgr.fonts_enumerated_);

  EXPECT_TRUE(font_mgr.EnsureFontsEnumerated());
  EXPECT_TRUE(font_mgr.fonts_enumerated_);

  // Calling again should be a no-op.
  EXPECT_TRUE(font_mgr.EnsureFontsEnumerated());
  EXPECT_TRUE(font_mgr.fonts_enumerated_);
}

TEST(CFGASFontMgr, LegacyCallbackReentryDoesNotWait) {
  CFGAS_FontMgr font_mgr;
  font_mgr.fonts_enumerating_thread_ = std::thread::id();
  EXPECT_TRUE(font_mgr.CanWaitForFontEnumeration());

  ScopedLegacyEmbedderCallback callback_gate;
  EXPECT_FALSE(font_mgr.CanWaitForFontEnumeration());
}

TEST(CFGASFontMgr, ProviderReplacementPublishesCompleteEpoch) {
  CFX_FontMapper font_mapper;
  CFGAS_FontMgr font_mgr;
  font_mgr.font_mapper_for_testing_ = &font_mapper;

  int initial_enumeration_count = 0;
  int old_enumeration_count = 0;
  int new_enumeration_count = 0;
  bool nested_refresh_result = false;
  font_mapper.SetSystemFontInfo(std::make_unique<CompleteEpochSystemFontInfo>(
      "InitialProvider", &initial_enumeration_count));
  ASSERT_TRUE(font_mgr.EnumFonts());
  ASSERT_TRUE(font_mgr.installed_fonts_);
  const uint64_t initial_generation =
      font_mgr.installed_fonts_->font_info_generation_;

  font_mapper.SetSystemFontInfo(std::make_unique<ReplacingEpochSystemFontInfo>(
      &font_mgr, &old_enumeration_count, &new_enumeration_count,
      &nested_refresh_result));

  EXPECT_EQ(CFX_FontMapper::InstalledFontLoadResult::Status::kStale,
            font_mapper.LoadInstalledFonts().status);
  EXPECT_TRUE(nested_refresh_result);
  EXPECT_EQ(initial_generation,
            font_mgr.installed_fonts_->font_info_generation_);
  EXPECT_EQ(1, initial_enumeration_count);
  EXPECT_EQ(1, old_enumeration_count);

  ASSERT_TRUE(font_mgr.EnsureFontsEnumerated());
  EXPECT_EQ(1, new_enumeration_count);
  ASSERT_TRUE(font_mgr.installed_fonts_);
  EXPECT_EQ(font_mapper.GetSystemFontInfoGeneration(),
            font_mgr.installed_fonts_->font_info_generation_);
  ASSERT_EQ(1u, font_mgr.installed_fonts_->fonts_.size());
  EXPECT_EQ(L"ReplacementProvider",
            font_mgr.installed_fonts_->fonts_.front()->face_name_);
  EXPECT_EQ(CFX_FontMapper::InstalledFontLoadResult::Status::kComplete,
            font_mapper.LoadInstalledFonts().status);
}

TEST(CFGASFontMgr, RefreshKeepsPublishedSnapshotAlive) {
  CFGAS_FontMgr font_mgr;
  ASSERT_TRUE(font_mgr.EnsureFontsEnumerated());
  ASSERT_TRUE(font_mgr.installed_fonts_);
  ASSERT_FALSE(font_mgr.installed_fonts_->fonts_.empty());
  RetainPtr<CFGAS_FontMgr::FontDescriptorCollection> old_fonts =
      font_mgr.installed_fonts_;

  ASSERT_TRUE(font_mgr.EnumFonts());
  EXPECT_NE(old_fonts, font_mgr.installed_fonts_);
  EXPECT_TRUE(font_mgr.GetFaceForDescriptor(old_fonts.Get(),
                                            old_fonts->fonts_.front().get()));
}

#endif  // !BUILDFLAG(IS_WIN)
