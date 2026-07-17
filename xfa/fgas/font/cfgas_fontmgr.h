// Copyright 2014 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#ifndef XFA_FGAS_FONT_CFGAS_FONTMGR_H_
#define XFA_FGAS_FONT_CFGAS_FONTMGR_H_

#include <stdint.h>

#include <array>
#include <condition_variable>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <thread>
#include <vector>

#include "build/build_config.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/fx_codepage_forward.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/unowned_ptr.h"
#include "core/fxcrt/widestring.h"
#include "core/fxge/cfx_face.h"
#include "core/fxge/cfx_fontmapper.h"

class CFGAS_GEFont;
class CFX_CTTNameTable;

#if BUILDFLAG(IS_WIN)
struct FX_FONTSIGNATURE {
  std::array<uint32_t, 4> fsUsb;
  std::array<uint32_t, 2> fsCsb;
};

inline bool operator==(const FX_FONTSIGNATURE& left,
                       const FX_FONTSIGNATURE& right) {
  return left.fsUsb[0] == right.fsUsb[0] && left.fsUsb[1] == right.fsUsb[1] &&
         left.fsUsb[2] == right.fsUsb[2] && left.fsUsb[3] == right.fsUsb[3] &&
         left.fsCsb[0] == right.fsCsb[0] && left.fsCsb[1] == right.fsCsb[1];
}

struct FX_FONTDESCRIPTOR {
  wchar_t wsFontFace[32];
  uint32_t dwFontStyles;
  FX_Charset uCharSet;
  FX_FONTSIGNATURE FontSignature;
};

inline bool operator==(const FX_FONTDESCRIPTOR& left,
                       const FX_FONTDESCRIPTOR& right) {
  return left.uCharSet == right.uCharSet &&
         left.dwFontStyles == right.dwFontStyles &&
         left.FontSignature == right.FontSignature &&
         UNSAFE_TODO(wcscmp(left.wsFontFace, right.wsFontFace)) == 0;
}

#else  // BUILDFLAG(IS_WIN)

// Represents metadata about a font that isn't necessarily loaded yet.
class CFGAS_FontDescriptor {
 public:
  struct Rank {
   public:
    size_t font_index;
    int32_t penalty;

    friend auto operator<=>(const Rank& lhs, const Rank& rhs) {
      return lhs.penalty <=> rhs.penalty;
    }
  };

  CFGAS_FontDescriptor();
  ~CFGAS_FontDescriptor();

  bool VerifyUnicode(const RetainPtr<CFX_Face>& face, wchar_t unicode) const;
  RetainPtr<CFX_Face> GetFaceForCurrentThread(
      RetainPtr<CFX_FontMapper::FontCacheEntry> cache_entry) const;

  size_t font_index_ = 0;
  int32_t face_index_ = 0;
  uint32_t font_styles_ = 0;
  WideString face_name_;
  std::unique_ptr<CFX_CTTNameTable> family_names_;
  std::array<uint32_t, 4> usb_ = {};
  std::array<uint32_t, 2> csb_ = {};
};

#endif  // BUILDFLAG(IS_WIN)

class CFGAS_FontMgr {
 public:
  CFGAS_FontMgr();
  ~CFGAS_FontMgr();

  bool EnumFonts();
  RetainPtr<CFGAS_GEFont> GetFontByCodePage(FX_CodePage wCodePage,
                                            uint32_t dwFontStyles,
                                            const wchar_t* pszFontFamily);
  RetainPtr<CFGAS_GEFont> GetFontByUnicode(wchar_t wUnicode,
                                           uint32_t dwFontStyles,
                                           const wchar_t* pszFontFamily);
  RetainPtr<CFGAS_GEFont> LoadFont(const wchar_t* pszFontFamily,
                                   uint32_t dwFontStyles,
                                   FX_CodePage wCodePage);

 private:
  friend class CFGASFontMgr_LazyEnumeration_Test;
  friend class CFGASFontMgr_LegacyCallbackReentryDoesNotWait_Test;
  friend class CFGASFontMgr_ProviderReplacementPublishesCompleteEpoch_Test;
  friend class CFGASFontMgr_RefreshKeepsPublishedSnapshotAlive_Test;

  RetainPtr<CFGAS_GEFont> GetFontByUnicodeImpl(wchar_t wUnicode,
                                               uint32_t dwFontStyles,
                                               const wchar_t* pszFontFamily,
                                               uint32_t dwHash,
                                               FX_CodePage wCodePage,
                                               uint16_t wBitField);

#if BUILDFLAG(IS_WIN)
  const FX_FONTDESCRIPTOR* FindFont(const wchar_t* pszFontFamily,
                                    uint32_t dwFontStyles,
                                    bool matchParagraphStyle,
                                    FX_CodePage wCodePage,
                                    uint32_t dwUSB,
                                    wchar_t wUnicode);

#else   // BUILDFLAG(IS_WIN)
  enum class FontEnumerationMode { kIfNeeded, kRefresh };

  using FontDescriptorVector =
      std::vector<std::unique_ptr<CFGAS_FontDescriptor>>;

  class FontDescriptorCollection final : public Retainable {
   public:
    CONSTRUCT_VIA_MAKE_RETAIN;

    const uint64_t font_info_generation_;
    FontDescriptorVector fonts_;

   private:
    explicit FontDescriptorCollection(uint64_t font_info_generation);
    ~FontDescriptorCollection() override;
  };

  RetainPtr<FontDescriptorCollection> EnumerateFontsFromFontMapper();
  CFX_FontMapper* GetFontMapper() const;
  void RegisterFace(RetainPtr<CFX_Face> face,
                    size_t font_index,
                    int face_index,
                    const WideString& face_name,
                    FontDescriptorVector* fonts);
  void RegisterFaces(
      const RetainPtr<CFX_FontMapper::FontCacheEntry>& cache_entry,
      size_t font_index,
      const WideString& face_name,
      FontDescriptorVector* fonts);
  std::vector<CFGAS_FontDescriptor::Rank> MatchFonts(FX_CodePage wCodePage,
                                                     uint32_t dwFontStyles,
                                                     const WideString& FontName,
                                                     wchar_t wcUnicode);
  RetainPtr<CFX_Face> GetFaceForDescriptor(
      const FontDescriptorCollection* fonts,
      const CFGAS_FontDescriptor* descriptor);
  RetainPtr<CFGAS_GEFont> LoadFontInternal(RetainPtr<CFX_Face> face);
  bool EnsureFontsEnumerated();
  bool EnumerateFonts(FontEnumerationMode mode);
  bool CanWaitForFontEnumeration() const;
  bool HasCurrentFontSnapshotLocked() const;
#endif  // BUILDFLAG(IS_WIN)

  // Guards metadata caches only. Live CFGAS_GEFont / CFX_Face instances stay
  // with their callers so each face remains bound to its owning thread's
  // FreeType library.
  mutable std::recursive_mutex mutex_;
  std::set<wchar_t> failed_unicodes_set_;

#if BUILDFLAG(IS_WIN)
  std::deque<FX_FONTDESCRIPTOR> font_faces_;
#else
  bool fonts_enumerated_ = false;
  bool fonts_enumerating_ = false;
  std::thread::id fonts_enumerating_thread_;
  std::condition_variable_any fonts_enumerated_cv_;
  RetainPtr<FontDescriptorCollection> installed_fonts_;
  std::map<uint32_t, std::vector<CFGAS_FontDescriptor::Rank>>
      hash_to_candidates_map_;
  UnownedPtr<CFX_FontMapper> font_mapper_for_testing_;
#endif  // BUILDFLAG(IS_WIN)
};

#endif  // XFA_FGAS_FONT_CFGAS_FONTMGR_H_
