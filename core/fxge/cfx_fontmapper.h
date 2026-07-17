// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef CORE_FXGE_CFX_FONTMAPPER_H_
#define CORE_FXGE_CFX_FONTMAPPER_H_

#include <stdint.h>

#include <array>
#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

#include "build/build_config.h"
#include "core/fxcrt/bytestring.h"
#include "core/fxcrt/cfx_read_only_container_stream.h"
#include "core/fxcrt/fixed_size_data_vector.h"
#include "core/fxcrt/fx_codepage_forward.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/scoped_legacy_embedder_callback.h"
#include "core/fxge/cfx_face.h"
#include "core/fxge/cfx_standardfont.h"

class CFX_SubstFont;
class SystemFontInfoIface;

class CFX_FontMapper {
 public:
  struct InstalledFontLoadResult {
    enum class Status {
      kComplete,
      kWouldBlock,
      kStale,
    };

    // Identifies the current provider epoch when the attempt returns. Only a
    // kComplete result guarantees that this epoch's installed-font catalog is
    // final; no provider and version-2 providers yield a complete empty
    // catalog. kWouldBlock and kStale never authorize publication for this
    // generation.
    Status status;
    uint64_t generation;
  };

  class FontCacheEntry final : public Retainable {
   public:
    CONSTRUCT_VIA_MAKE_RETAIN;

    RetainPtr<CFX_ReadOnlyFixedSizeDataVectorStream> FontStream() {
      return font_stream_;
    }

   private:
    explicit FontCacheEntry(FixedSizeDataVector<uint8_t>&& data);
    ~FontCacheEntry() override;

    const RetainPtr<CFX_ReadOnlyFixedSizeDataVectorStream> font_stream_;
  };

  CFX_FontMapper();
  ~CFX_FontMapper();

  static constexpr uint32_t MakeTag(char c1, char c2, char c3, char c4) {
    return static_cast<uint8_t>(c1) << 24 | static_cast<uint8_t>(c2) << 16 |
           static_cast<uint8_t>(c3) << 8 | static_cast<uint8_t>(c4);
  }

  std::optional<uint64_t> SetSystemFontInfo(
      std::unique_ptr<SystemFontInfoIface> font_info,
      bool skip_font_enumeration = false);
  std::optional<uint64_t> ClearSystemFontInfo();
  std::shared_ptr<SystemFontInfoIface> TakeSystemFontInfo();
  void BeginSystemFontInfoShutdown();
  bool AcceptsSystemFontInfoConfiguration() const;
  void PurgeUnusedFontData();
  void AddInstalledFont(const ByteString& name, FX_Charset charset);
  InstalledFontLoadResult LoadInstalledFonts();

  RetainPtr<CFX_Face> FindSubstFace(const ByteString& face_name,
                                    bool is_truetype,
                                    uint32_t flags,
                                    int weight,
                                    int italic_angle,
                                    FX_CodePage code_page,
                                    CFX_SubstFont* subst_font);

  size_t GetFaceSize() const;
  // `index` must be less than GetFaceSize().
  ByteString GetFaceName(size_t index) const;
  bool HasInstalledFont(ByteStringView name) const;
  bool HasLocalizedFont(ByteStringView name) const;

#if BUILDFLAG(IS_WIN)
  std::optional<ByteString> InstalledFontNameStartingWith(
      const ByteString& name) const;
  std::optional<ByteString> LocalizedFontNameStartingWith(
      const ByteString& name) const;
#endif  // BUILDFLAG(IS_WIN)

#ifdef PDF_ENABLE_XFA
  uint64_t GetSystemFontInfoGeneration() const;
  std::optional<ByteString> GetFaceNameForGeneration(
      size_t index,
      uint64_t expected_generation) const;
  RetainPtr<FontCacheEntry> GetFontCacheEntryForIndex(
      size_t index,
      uint64_t expected_generation,
      bool retain_in_cache);
#endif  // PDF_ENABLE_XFA

 private:
  friend class TestFontMapper;

  class ScopedFontDeleter;
  struct CachedFaceData {
    RetainPtr<FontCacheEntry> cache_entry;
    uint32_t face_index = 0;
  };
  struct ExternalFaceData {
    CachedFaceData cached_face;
    ByteString face_name;
    FX_Charset charset;
    uint64_t generation = 0;
    bool got_external_face_name = false;
  };
  struct SystemFontInfoSnapshot {
    std::shared_ptr<SystemFontInfoIface> font_info;
    uint64_t generation = 0;
  };

  template <typename Callback>
  decltype(auto) WithSystemFontInfo(Callback&& callback) const {
    ScopedLegacyEmbedderCallback callback_gate;
    SystemFontInfoSnapshot snapshot;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      snapshot.font_info = font_info_;
      snapshot.generation = font_info_generation_;
    }
    return std::forward<Callback>(callback)(snapshot);
  }

  std::optional<uint64_t> ReplaceSystemFontInfo(
      std::shared_ptr<SystemFontInfoIface> font_info,
      bool skip_font_enumeration);
  bool IsSystemFontInfoGenerationCurrent(uint64_t generation) const;
  bool SkipFontEnumeration() const;
  void ClearSystemFontInfoStateLocked();
  uint32_t GetChecksumFromTT(SystemFontInfoIface* font_info, void* font_handle);
  ByteString GetPSNameFromTT(SystemFontInfoIface* font_info, void* font_handle);
  ByteString MatchInstalledFonts(const ByteString& norm_name);
  RetainPtr<CFX_Face> UseInternalSubst(
      std::optional<CFX_StandardFont::Index> base_font,
      int weight,
      int italic_angle,
      int pitch_family,
      CFX_SubstFont* subst_font);
  RetainPtr<CFX_Face> UseExternalSubst(void* font_handle,
                                       ByteString face_name,
                                       int weight,
                                       bool is_italic,
                                       int italic_angle,
                                       FX_Charset charset,
                                       CFX_SubstFont* subst_font);
  std::optional<ExternalFaceData> LoadExternalFaceData(
      const SystemFontInfoSnapshot& snapshot,
      void* font_handle,
      ByteString face_name,
      int weight,
      bool is_italic,
      FX_Charset charset);
  RetainPtr<CFX_Face> CreateExternalSubstFace(
      ExternalFaceData external_face_data,
      int weight,
      bool is_italic,
      int italic_angle,
      CFX_SubstFont* subst_font);
  RetainPtr<CFX_Face> GetCachedTTCFace(void* font_handle,
                                       size_t ttc_size,
                                       size_t data_size);
  RetainPtr<CFX_Face> GetCachedFace(void* font_handle,
                                    ByteString subst_name,
                                    int weight,
                                    bool is_italic,
                                    size_t data_size);
  CachedFaceData GetCachedTTCFaceData(const SystemFontInfoSnapshot& snapshot,
                                      void* font_handle,
                                      size_t ttc_size,
                                      size_t data_size);
  CachedFaceData GetCachedFaceData(const SystemFontInfoSnapshot& snapshot,
                                   void* font_handle,
                                   const ByteString& subst_name,
                                   int weight,
                                   bool is_italic,
                                   size_t data_size);
  RetainPtr<CFX_Face> GetOrCreateFaceForCurrentThread(CachedFaceData face_data);

  using NameWeightItalic = std::tuple<ByteString, int, bool>;
  using SizeChecksum = std::tuple<size_t, uint32_t>;

  RetainPtr<FontCacheEntry> GetFontCacheEntry(const ByteString& face_name,
                                              int weight,
                                              bool italic);
  bool FontListLoadingForTesting() const;
  size_t FontCacheEntryCountForTesting() const;
  size_t TTCFontCacheEntryCountForTesting() const;
#ifdef PDF_ENABLE_XFA
  size_t XFAFontCacheEntryCountForTesting() const;
#endif
  RetainPtr<FontCacheEntry> AddFontCacheEntry(
      const ByteString& face_name,
      int weight,
      bool italic,
      FixedSizeDataVector<uint8_t> data);

  RetainPtr<FontCacheEntry> GetTTCFontCacheEntry(size_t ttc_size,
                                                 uint32_t checksum);
  RetainPtr<FontCacheEntry> AddTTCFontCacheEntry(
      size_t ttc_size,
      uint32_t checksum,
      FixedSizeDataVector<uint8_t> data);

  struct FaceData {
    ByteString name;
    uint32_t charset;
  };

  mutable std::mutex mutex_;
  std::condition_variable list_loaded_cv_;
  bool list_loaded_ = false;
  bool list_loading_ = false;
  std::optional<uint64_t> list_loading_generation_;
  bool skip_font_enumeration_ = false;
  ByteString last_family_;
  std::vector<FaceData> face_array_;
  std::shared_ptr<SystemFontInfoIface> font_info_;
  uint64_t font_info_generation_ = 0;
  bool accepts_system_font_info_configuration_ = true;
  std::vector<ByteString> installed_ttfonts_;
  std::vector<std::pair<ByteString, ByteString>> localized_ttfonts_;
  std::map<ByteString, ByteString> normalized_ttfonts_;
  std::map<ByteString, ByteString> normalized_localized_ttfonts_;
  std::map<NameWeightItalic, RetainPtr<FontCacheEntry>> face_map_;
  std::map<SizeChecksum, RetainPtr<FontCacheEntry>> ttc_face_map_;
#ifdef PDF_ENABLE_XFA
  std::map<size_t, RetainPtr<FontCacheEntry>> xfa_face_map_;
#endif
};

#endif  // CORE_FXGE_CFX_FONTMAPPER_H_
