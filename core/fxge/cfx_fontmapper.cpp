// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fxge/cfx_fontmapper.h"

#include <stdint.h>

#include <algorithm>
#include <memory>
#include <mutex>
#include <utility>

#include "build/build_config.h"
#include "core/fxcrt/check_op.h"
#include "core/fxcrt/containers/contains.h"
#include "core/fxcrt/data_vector.h"
#include "core/fxcrt/fx_codepage.h"
#include "core/fxcrt/fx_extension.h"
#include "core/fxcrt/fx_memory.h"
#include "core/fxcrt/unowned_ptr.h"
#include "core/fxcrt/unowned_ptr_exclusion.h"
#include "core/fxge/cfx_standardfont.h"
#include "core/fxge/cfx_substfont.h"
#include "core/fxge/cfx_threadfontcontext.h"
#include "core/fxge/fx_font.h"
#include "core/fxge/systemfontinfo_iface.h"

namespace {

constexpr size_t kMaxFontMapperCacheEntries = 256;

struct AltFontFamily {
  const char* font_name_;    // Raw, POD struct.
  const char* font_family_;  // Raw, POD struct.
};

constexpr AltFontFamily kAltFontFamilies[] = {
    {"AGaramondPro", "Adobe Garamond Pro"},
    {"BankGothicBT-Medium", "BankGothic Md BT"},
    {"ForteMT", "Forte"},
};

#if BUILDFLAG(IS_LINUX) || BUILDFLAG(IS_CHROMEOS) || defined(OS_ASMJS)
const char kNarrowFamily[] = "LiberationSansNarrow";
#elif BUILDFLAG(IS_ANDROID)
const char kNarrowFamily[] = "RobotoCondensed";
#else
const char kNarrowFamily[] = "ArialNarrow";
#endif  // BUILDFLAG(IS_LINUX) || BUILDFLAG(IS_CHROMEOS) || defined(OS_ASMJS)

ByteString TT_NormalizeName(ByteString norm) {
  norm.Remove(' ');
  norm.Remove('-');
  norm.Remove(',');
  auto pos = norm.Find('+');
  if (pos.has_value() && pos.value() != 0) {
    norm = norm.First(pos.value());
  }
  norm.MakeLower();
  return norm;
}

const char* GetFontFamily(uint32_t nStyle, const ByteString& fontname) {
  if (fontname.Contains("Script")) {
    if (FontStyleIsForceBold(nStyle)) {
      return "ScriptMTBold";
    }
    if (fontname.Contains("Palace")) {
      return "PalaceScriptMT";
    } else if (fontname.Contains("French")) {
      return "FrenchScriptMT";
    } else if (fontname.Contains("FreeStyle")) {
      return "FreeStyleScript";
    }
    return nullptr;
  }
  for (const auto& alternate : kAltFontFamilies) {
    if (fontname.Contains(alternate.font_name_)) {
      return alternate.font_family_;
    }
  }
  return nullptr;
}

ByteString ParseStyle(const ByteString& bsStyle, size_t iStart) {
  ByteStringView bsRegion = bsStyle.AsStringView().Substr(iStart);
  size_t index = bsRegion.Find(',').value_or(bsRegion.GetLength());
  return ByteString(bsRegion.First(index));
}

struct FX_FontStyle {
  const char* name;
  size_t len;
  uint32_t style;
};

constexpr FX_FontStyle kFontStyles[] = {
    {"Regular", 7, pdfium::kFontStyleNormal},
    {"Reg", 3, pdfium::kFontStyleNormal},
    {"BoldItalic", 10, pdfium::kFontStyleForceBold | pdfium::kFontStyleItalic},
    {"Italic", 6, pdfium::kFontStyleItalic},
    {"Bold", 4, pdfium::kFontStyleForceBold},
};

const FX_FontStyle* GetStyleType(ByteStringView font_name,
                                 bool reverse_search) {
  if (font_name.IsEmpty()) {
    return nullptr;
  }

  for (const FX_FontStyle& style : kFontStyles) {
    if (style.len > font_name.GetLength()) {
      continue;
    }

    ByteStringView style_view =
        reverse_search ? font_name.Last(style.len) : font_name.First(style.len);
    if (style_view == style.name) {
      return &style;
    }
  }
  return nullptr;
}

bool ParseStyles(const ByteString& style_str,
                 bool* is_style_available,
                 int* weight,
                 uint32_t* style) {
  if (style_str.IsEmpty()) {
    return false;
  }

  size_t i = 0;
  bool is_first_item = true;
  while (i < style_str.GetLength()) {
    ByteString buf = ParseStyle(style_str, i);
    const FX_FontStyle* style_result =
        GetStyleType(buf.AsStringView(), /*reverse_search=*/false);
    if ((i && !*is_style_available) || (!i && !style_result)) {
      return true;
    }

    uint32_t parsed_style;
    if (style_result) {
      *is_style_available = true;
      parsed_style = style_result->style;
    } else {
      parsed_style = pdfium::kFontStyleNormal;
    }

    if (FontStyleIsForceBold(parsed_style)) {
      // If we're already bold, then we're double bold, use special weight.
      if (FontStyleIsForceBold(*style)) {
        *weight = pdfium::kFontWeightExtraBold;
      } else {
        *weight = pdfium::kFontWeightBold;
        *style |= pdfium::kFontStyleForceBold;
      }

      is_first_item = false;
    }
    if (FontStyleIsItalic(parsed_style) && FontStyleIsForceBold(parsed_style)) {
      *style |= pdfium::kFontStyleItalic;
    } else if (FontStyleIsItalic(parsed_style)) {
      if (!is_first_item) {
        return true;
      }

      *style |= pdfium::kFontStyleItalic;
      break;
    }
    i += buf.GetLength() + 1;
  }
  return false;
}

bool CheckSupportThirdPartFont(const ByteString& name, int* pitch_family) {
  if (name != "MyriadPro") {
    return false;
  }
  *pitch_family &= ~pdfium::kFontPitchFamilyRoman;
  return true;
}

bool IsStylableBaseFont(CFX_StandardFont::Index base_font) {
  return base_font == CFX_StandardFont::kCourier ||
         base_font == CFX_StandardFont::kHelvetica ||
         base_font == CFX_StandardFont::kTimes;
}

uint32_t GetStyleFromBaseFont(CFX_StandardFont::Index base_font) {
  uint32_t style = pdfium::kFontStyleNormal;
  if (base_font < CFX_StandardFont::kSymbol) {
    int pos = base_font % 4;
    if (pos == 1 || pos == 2) {
      style |= pdfium::kFontStyleForceBold;
    }
    if (pos / 2) {
      style |= pdfium::kFontStyleItalic;
    }
  }
  return style;
}

int GetPitchFamilyFromBaseFont(CFX_StandardFont::Index base_font) {
  if (base_font < 4) {
    return pdfium::kFontPitchFamilyFixed;
  }
  if (base_font >= 8) {
    return pdfium::kFontPitchFamilyRoman;
  }
  return 0;
}

int GetPitchFamilyFromFlags(uint32_t flags) {
  int pitch_family = 0;
  if (FontStyleIsSerif(flags)) {
    pitch_family |= pdfium::kFontPitchFamilyRoman;
  }
  if (FontStyleIsScript(flags)) {
    pitch_family |= pdfium::kFontPitchFamilyScript;
  }
  if (FontStyleIsFixedPitch(flags)) {
    pitch_family |= pdfium::kFontPitchFamilyFixed;
  }
  return pitch_family;
}

CFX_StandardFont::Index AdjustBaseFontForStyle(
    CFX_StandardFont::Index base_font,
    uint32_t style) {
  if (!style || !IsStylableBaseFont(base_font)) {
    return base_font;
  }
  int base_int = base_font;
  if (FontStyleIsForceBold(style) && FontStyleIsItalic(style)) {
    base_int += 2;
  } else if (FontStyleIsForceBold(style)) {
    base_int += 1;
  } else if (FontStyleIsItalic(style)) {
    base_int += 3;
  }
  return static_cast<CFX_StandardFont::Index>(base_int);
}

FX_Charset GetCharset(FX_CodePage code_page,
                      std::optional<CFX_StandardFont::Index> base_font,
                      uint32_t flags) {
  if (code_page != FX_CodePage::kDefANSI) {
    return FX_GetCharsetFromCodePage(code_page);
  }
  if (FontStyleIsSymbolic(flags) && !base_font.has_value()) {
    return FX_Charset::kSymbol;
  }
  return FX_Charset::kANSI;
}

ByteString GetSubstName(const ByteString& name, bool is_truetype) {
  ByteString subst_name = name;
  if (is_truetype && name.Front() == '@') {
    subst_name.Delete(0);
  } else {
    subst_name.Remove(' ');
  }
  MaybeRemoveSubsettedFontPrefix(subst_name);
  std::optional<CFX_StandardFont::Index> std_font =
      CFX_StandardFont::GetStandardFontIndex(subst_name);
  if (std_font) {
    subst_name = CFX_StandardFont::GetCanonicalFontName(*std_font);
  }
  return subst_name;
}

ByteString GetFontNameFromFace(const CFX_Face& face) {
  ByteString family_name = face.GetFamilyName();
  if (family_name.IsEmpty()) {
    return ByteString();
  }

  ByteString style_name = face.GetStyleName();
  if (!style_name.IsEmpty() && style_name != "Regular") {
    family_name += ' ';
    family_name += style_name;
  }
  return family_name;
}

bool IsNarrowFontName(const ByteString& name) {
  static const char kNarrowFonts[][10] = {"Narrow", "Condensed"};
  for (const char* font : kNarrowFonts) {
    std::optional<size_t> pos = name.Find(font);
    if (pos.has_value() && pos.value() != 0) {
      return true;
    }
  }
  return false;
}

template <typename CacheMap>
bool MakeSpaceInFontCacheMap(CacheMap* cache_map) {
  while (cache_map->size() >= kMaxFontMapperCacheEntries) {
    auto entry_to_erase = std::ranges::find_if(
        *cache_map,
        [](const auto& entry) { return entry.second->HasOneRef(); });
    if (entry_to_erase == cache_map->end()) {
      return false;
    }
    cache_map->erase(entry_to_erase);
  }
  return true;
}

template <typename CacheMap>
void PurgeUnusedFontCacheEntries(CacheMap* cache_map) {
  std::erase_if(*cache_map,
                [](const auto& entry) { return entry.second->HasOneRef(); });
}

}  // namespace

class CFX_FontMapper::ScopedFontDeleter {
 public:
  FX_STACK_ALLOCATED();

  ScopedFontDeleter(SystemFontInfoIface* font_info, void* font)
      : font_info_(font_info), font_(font) {}
  ~ScopedFontDeleter() { font_info_->DeleteFont(font_); }

 private:
  UnownedPtr<SystemFontInfoIface> const font_info_;
  UNOWNED_PTR_EXCLUSION void* const font_;  // void type incompatible.
};

CFX_FontMapper::CFX_FontMapper() = default;

CFX_FontMapper::~CFX_FontMapper() {
  BeginSystemFontInfoShutdown();
}

std::optional<uint64_t> CFX_FontMapper::SetSystemFontInfo(
    std::unique_ptr<SystemFontInfoIface> font_info,
    bool skip_font_enumeration) {
  if (!font_info) {
    return std::nullopt;
  }
  return ReplaceSystemFontInfo(
      std::shared_ptr<SystemFontInfoIface>(std::move(font_info)),
      skip_font_enumeration);
}

std::optional<uint64_t> CFX_FontMapper::ClearSystemFontInfo() {
  return ReplaceSystemFontInfo(nullptr, /*skip_font_enumeration=*/false);
}

std::shared_ptr<SystemFontInfoIface> CFX_FontMapper::TakeSystemFontInfo() {
  ScopedLegacyEmbedderCallback callback_gate;
  std::lock_guard<std::mutex> lock(mutex_);
  if (!accepts_system_font_info_configuration_) {
    return nullptr;
  }
  std::shared_ptr<SystemFontInfoIface> font_info = std::move(font_info_);
  ClearSystemFontInfoStateLocked();
  skip_font_enumeration_ = false;
  ++font_info_generation_;
  return font_info;
}

std::optional<uint64_t> CFX_FontMapper::ReplaceSystemFontInfo(
    std::shared_ptr<SystemFontInfoIface> font_info,
    bool skip_font_enumeration) {
  ScopedLegacyEmbedderCallback callback_gate;
  std::shared_ptr<SystemFontInfoIface> old_font_info;
  uint64_t generation = 0;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!accepts_system_font_info_configuration_) {
      return std::nullopt;
    }
    ClearSystemFontInfoStateLocked();
    old_font_info = std::move(font_info_);
    font_info_ = std::move(font_info);
    skip_font_enumeration_ = skip_font_enumeration;
    generation = ++font_info_generation_;
  }
  // `SystemFontInfoIface` destruction can invoke an embedder Release callback.
  // Keep it inside the callback gate, but outside the mapper mutex.
  old_font_info.reset();
  return generation;
}

void CFX_FontMapper::BeginSystemFontInfoShutdown() {
  ScopedLegacyEmbedderCallback callback_gate;
  std::shared_ptr<SystemFontInfoIface> old_font_info;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!accepts_system_font_info_configuration_) {
      return;
    }
    accepts_system_font_info_configuration_ = false;
    old_font_info = std::move(font_info_);
    ClearSystemFontInfoStateLocked();
    skip_font_enumeration_ = false;
    ++font_info_generation_;
  }
  old_font_info.reset();
}

bool CFX_FontMapper::AcceptsSystemFontInfoConfiguration() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return accepts_system_font_info_configuration_;
}

bool CFX_FontMapper::IsSystemFontInfoGenerationCurrent(
    uint64_t generation) const {
  std::lock_guard<std::mutex> lock(mutex_);
  return font_info_ && font_info_generation_ == generation;
}

bool CFX_FontMapper::SkipFontEnumeration() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return skip_font_enumeration_;
}

void CFX_FontMapper::PurgeUnusedFontData() {
  std::lock_guard<std::mutex> lock(mutex_);
  PurgeUnusedFontCacheEntries(&face_map_);
  PurgeUnusedFontCacheEntries(&ttc_face_map_);
#ifdef PDF_ENABLE_XFA
  PurgeUnusedFontCacheEntries(&xfa_face_map_);
#endif
}

void CFX_FontMapper::ClearSystemFontInfoStateLocked() {
  list_loaded_ = false;
  last_family_.clear();
  face_array_.clear();
  installed_ttfonts_.clear();
  localized_ttfonts_.clear();
  normalized_ttfonts_.clear();
  normalized_localized_ttfonts_.clear();
  face_map_.clear();
  ttc_face_map_.clear();
#ifdef PDF_ENABLE_XFA
  xfa_face_map_.clear();
#endif
}

uint32_t CFX_FontMapper::GetChecksumFromTT(SystemFontInfoIface* font_info,
                                           void* font_handle) {
  uint32_t buffer[256];
  font_info->GetFontData(font_handle, SystemFontInfoIface::kTableTTCF,
                         pdfium::as_writable_byte_span(buffer));

  uint32_t checksum = 0;
  for (auto x : buffer) {
    checksum += x;
  }
  return checksum;
}

ByteString CFX_FontMapper::GetPSNameFromTT(SystemFontInfoIface* font_info,
                                           void* font_handle) {
  size_t size =
      font_info->GetFontData(font_handle, SystemFontInfoIface::kTableNAME, {});
  if (!size) {
    return ByteString();
  }

  DataVector<uint8_t> buffer(size);
  size_t bytes_read = font_info->GetFontData(
      font_handle, SystemFontInfoIface::kTableNAME, buffer);
  return bytes_read == size ? GetNameFromTT(buffer, 6) : ByteString();
}

void CFX_FontMapper::AddInstalledFont(const ByteString& name,
                                      FX_Charset charset) {
  uint64_t expected_generation = 0;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!font_info_ ||
        (list_loading_generation_.has_value() &&
         font_info_generation_ != list_loading_generation_.value())) {
      return;
    }
    expected_generation = font_info_generation_;
  }

  bool is_localized = std::any_of(name.begin(), name.end(), [](const char& c) {
    return static_cast<uint8_t>(c) > 0x80;
  });

  ByteString new_name;
  if (is_localized) {
    new_name = WithSystemFontInfo([this, &name, expected_generation](
                                      const SystemFontInfoSnapshot& snapshot) {
      SystemFontInfoIface* const font_info = snapshot.font_info.get();
      if (!font_info || snapshot.generation != expected_generation) {
        return ByteString();
      }

      void* font_handle = font_info->GetFont(name);
      if (!font_handle) {
        font_handle =
            font_info->MapFont(this, 0, false, FX_Charset::kDefault, 0, name);
        if (!font_handle) {
          return ByteString();
        }
      }

      ScopedFontDeleter scoped_font(font_info, font_handle);
      return GetPSNameFromTT(font_info, font_handle);
    });
  }

  std::lock_guard<std::mutex> lock(mutex_);
  if (!font_info_ || font_info_generation_ != expected_generation ||
      (list_loading_generation_.has_value() &&
       list_loading_generation_.value() != expected_generation)) {
    return;
  }
  face_array_.push_back({name, static_cast<uint32_t>(charset)});
  if (name == last_family_) {
    return;
  }
  if (is_localized && !new_name.IsEmpty()) {
    localized_ttfonts_.emplace_back(new_name, name);
    normalized_localized_ttfonts_[TT_NormalizeName(new_name)] = name;
  }
  installed_ttfonts_.push_back(name);
  normalized_ttfonts_[TT_NormalizeName(name)] = name;
  last_family_ = name;
}

CFX_FontMapper::InstalledFontLoadResult CFX_FontMapper::LoadInstalledFonts() {
  const bool is_legacy_callback_reentry =
      ScopedLegacyEmbedderCallback::IsEnteredForCurrentThread();
  uint64_t loading_generation = 0;
  {
    std::unique_lock<std::mutex> lock(mutex_);
    while (list_loading_) {
      if (is_legacy_callback_reentry) {
        return {InstalledFontLoadResult::Status::kWouldBlock,
                font_info_generation_};
      }
      list_loaded_cv_.wait(lock, [this] { return !list_loading_; });
    }
    if (list_loaded_) {
      return {InstalledFontLoadResult::Status::kComplete,
              font_info_generation_};
    }
    if (!font_info_) {
      list_loaded_ = true;
      return {InstalledFontLoadResult::Status::kComplete,
              font_info_generation_};
    }
    if (skip_font_enumeration_) {
      list_loaded_ = true;
      return {InstalledFontLoadResult::Status::kComplete,
              font_info_generation_};
    }

    list_loading_ = true;
    loading_generation = font_info_generation_;
    list_loading_generation_ = loading_generation;
  }

  const bool loaded = WithSystemFontInfo(
      [this, loading_generation](const SystemFontInfoSnapshot& snapshot) {
        SystemFontInfoIface* const font_info = snapshot.font_info.get();
        if (!font_info || snapshot.generation != loading_generation) {
          return false;
        }
        font_info->EnumFontList(this);
        return true;
      });

  InstalledFontLoadResult result;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    const bool complete = loaded && font_info_generation_ == loading_generation;
    list_loaded_ = complete;
    list_loading_ = false;
    list_loading_generation_.reset();
    result = {complete ? InstalledFontLoadResult::Status::kComplete
                       : InstalledFontLoadResult::Status::kStale,
              font_info_generation_};
  }
  list_loaded_cv_.notify_all();
  return result;
}

ByteString CFX_FontMapper::MatchInstalledFonts(const ByteString& norm_name) {
  for (;;) {
    InstalledFontLoadResult result = LoadInstalledFonts();
    if (result.status == InstalledFontLoadResult::Status::kStale) {
      continue;
    }
    if (result.status != InstalledFontLoadResult::Status::kComplete) {
      return ByteString();
    }

    std::lock_guard<std::mutex> lock(mutex_);
    if (!list_loaded_ || font_info_generation_ != result.generation) {
      continue;
    }
    auto installed_it = normalized_ttfonts_.find(norm_name);
    if (installed_it != normalized_ttfonts_.end()) {
      return installed_it->second;
    }
    auto localized_it = normalized_localized_ttfonts_.find(norm_name);
    return localized_it != normalized_localized_ttfonts_.end()
               ? localized_it->second
               : ByteString();
  }
}

RetainPtr<CFX_Face> CFX_FontMapper::UseInternalSubst(
    std::optional<CFX_StandardFont::Index> base_font,
    int weight,
    int italic_angle,
    int pitch_family,
    CFX_SubstFont* subst_font) {
  if (base_font.has_value()) {
    CFX_StandardFont::Index index = base_font.value();
    return CFX_ThreadFontContext::Get().GetOrCreateStandardFace(index);
  }

  subst_font->SetIsBuiltInGenericFont();
  subst_font->SetItalicAngle(italic_angle);
  if (weight) {
    subst_font->SetWeight(weight);
  }
  if (FontFamilyIsRoman(pitch_family)) {
    subst_font->UseChromeSerif();
    return CFX_ThreadFontContext::Get().GetOrCreateGenericSerifFace();
  }
  subst_font->SetFamily("Chrome Sans");
  return CFX_ThreadFontContext::Get().GetOrCreateGenericSansFace();
}

RetainPtr<CFX_Face> CFX_FontMapper::UseExternalSubst(
    void* font_handle,
    ByteString face_name,
    int weight,
    bool is_italic,
    int italic_angle,
    FX_Charset charset,
    CFX_SubstFont* subst_font) {
  std::optional<ExternalFaceData> external_face_data = WithSystemFontInfo(
      [this, font_handle, face_name = std::move(face_name), weight, is_italic,
       charset](const SystemFontInfoSnapshot& snapshot) mutable {
        if (!snapshot.font_info) {
          return std::optional<ExternalFaceData>();
        }
        return LoadExternalFaceData(snapshot, font_handle, std::move(face_name),
                                    weight, is_italic, charset);
      });
  return external_face_data.has_value()
             ? CreateExternalSubstFace(std::move(external_face_data).value(),
                                       weight, is_italic, italic_angle,
                                       subst_font)
             : nullptr;
}

std::optional<CFX_FontMapper::ExternalFaceData>
CFX_FontMapper::LoadExternalFaceData(const SystemFontInfoSnapshot& snapshot,
                                     void* font_handle,
                                     ByteString face_name,
                                     int weight,
                                     bool is_italic,
                                     FX_Charset charset) {
  SystemFontInfoIface* const font_info = snapshot.font_info.get();
  DCHECK(font_info);
  DCHECK(font_handle);

  std::optional<ExternalFaceData> external_face_data;
  {
    ScopedFontDeleter scoped_font(font_info, font_handle);
    if (!IsSystemFontInfoGenerationCurrent(snapshot.generation)) {
      return std::nullopt;
    }

    const bool got_external_face_name =
        font_info->GetFaceName(font_handle, &face_name);
    if (charset == FX_Charset::kDefault) {
      font_info->GetFontCharset(font_handle, &charset);
    }
    size_t ttc_size = font_info->GetFontData(
        font_handle, SystemFontInfoIface::kTableTTCF, {});
    size_t font_size = font_info->GetFontData(
        font_handle, SystemFontInfoIface::kTableNone, {});
    if (font_size == 0 && ttc_size == 0) {
      return std::nullopt;
    }

    CachedFaceData cached_face =
        ttc_size
            ? GetCachedTTCFaceData(snapshot, font_handle, ttc_size, font_size)
            : GetCachedFaceData(snapshot, font_handle, face_name, weight,
                                is_italic, font_size);
    if (!cached_face.cache_entry) {
      return std::nullopt;
    }

    external_face_data.emplace(
        ExternalFaceData{std::move(cached_face), std::move(face_name), charset,
                         snapshot.generation, got_external_face_name});
  }
  if (!IsSystemFontInfoGenerationCurrent(snapshot.generation)) {
    return std::nullopt;
  }
  return external_face_data;
}

RetainPtr<CFX_Face> CFX_FontMapper::CreateExternalSubstFace(
    ExternalFaceData external_face_data,
    int weight,
    bool is_italic,
    int italic_angle,
    CFX_SubstFont* subst_font) {
  if (!IsSystemFontInfoGenerationCurrent(external_face_data.generation)) {
    return nullptr;
  }

  RetainPtr<CFX_Face> face = GetOrCreateFaceForCurrentThread(
      std::move(external_face_data.cached_face));
  if (!face) {
    return nullptr;
  }
  if (!external_face_data.got_external_face_name) {
    ByteString maybe_face_name = GetFontNameFromFace(*face);
    if (!maybe_face_name.IsEmpty()) {
      external_face_data.face_name = maybe_face_name;
    }
  }
  subst_font->ConfigureExternalSubst(
      external_face_data.face_name, external_face_data.charset, weight,
      is_italic, italic_angle, face->IsBold(), face->IsItalic());
  return face;
}

RetainPtr<CFX_Face> CFX_FontMapper::FindSubstFace(const ByteString& name,
                                                  bool is_truetype,
                                                  uint32_t flags,
                                                  int weight,
                                                  int italic_angle,
                                                  FX_CodePage code_page,
                                                  CFX_SubstFont* subst_font) {
  if (weight == 0) {
    weight = pdfium::kFontWeightNormal;
  }

  if (!(flags & kFontUseExternAttr)) {
    weight = pdfium::kFontWeightNormal;
    italic_angle = 0;
  }
  const ByteString subst_name = GetSubstName(name, is_truetype);
  if (subst_name == "Symbol" && !is_truetype) {
    subst_font->SetFamily("Chrome Symbol");
    subst_font->SetCharset(FX_Charset::kSymbol);
    return UseInternalSubst(CFX_StandardFont::kSymbol, weight, italic_angle, 0,
                            subst_font);
  }
  if (subst_name == "ZapfDingbats") {
    subst_font->SetFamily("Chrome Dingbats");
    subst_font->SetCharset(FX_Charset::kSymbol);
    return UseInternalSubst(CFX_StandardFont::kDingbats, weight, italic_angle,
                            0, subst_font);
  }
  ByteString family;
  ByteString style;
  bool has_comma = false;
  std::optional<CFX_StandardFont::Index> std_font;
  {
    std::optional<size_t> pos = subst_name.Find(",");
    if (pos.has_value()) {
      family = subst_name.First(pos.value());
      std_font = CFX_StandardFont::GetStandardFontIndex(family);
      if (std_font) {
        family = CFX_StandardFont::GetCanonicalFontName(*std_font);
      }
      style = subst_name.Substr(pos.value() + 1);
      has_comma = true;
    } else {
      family = subst_name;
      std_font = CFX_StandardFont::GetStandardFontIndex(family);
    }
  }
  int pitch_family;
  uint32_t nStyle;
  bool has_hyphen = false;
  std::optional<CFX_StandardFont::Index> base_font;
  if (std_font.has_value() && std_font.value() < CFX_StandardFont::kSymbol) {
    base_font = std_font.value();
    nStyle = GetStyleFromBaseFont(*base_font);
    pitch_family = GetPitchFamilyFromBaseFont(*base_font);
  } else {
    nStyle = pdfium::kFontStyleNormal;
    if (!has_comma) {
      std::optional<size_t> pos = family.ReverseFind('-');
      if (pos.has_value()) {
        style = family.Substr(pos.value() + 1);
        family = family.First(pos.value());
        has_hyphen = true;
      }
    }
    if (!has_hyphen) {
      size_t nLen = family.GetLength();
      const FX_FontStyle* style_result =
          GetStyleType(family.AsStringView(), /*reverse_search=*/true);
      if (style_result) {
        family = family.First(nLen - style_result->len);
        nStyle |= style_result->style;
      }
    }
    pitch_family = GetPitchFamilyFromFlags(flags);
  }

  const int old_weight = weight;
  if (FontStyleIsForceBold(nStyle)) {
    weight = pdfium::kFontWeightBold;
  }

  bool is_style_available = false;
  if (ParseStyles(style, &is_style_available, &weight, &nStyle)) {
    family = subst_name;
    base_font = std::nullopt;
  }

  bool has_font_info = false;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    has_font_info = !!font_info_;
  }
  if (!has_font_info) {
    return UseInternalSubst(base_font, old_weight, italic_angle, pitch_family,
                            subst_font);
  }

  const FX_Charset Charset = GetCharset(code_page, base_font, flags);
  const bool is_cjk = FX_CharSetIsCJK(Charset);
  bool is_italic = FontStyleIsItalic(nStyle);

  const char* maybe_family = GetFontFamily(nStyle, family);
  if (maybe_family) {
    family = ByteString(maybe_family);
  }

  ByteString match = MatchInstalledFonts(TT_NormalizeName(family));
  if (match.IsEmpty() && family != subst_name &&
      (!has_comma && (!has_hyphen || (has_hyphen && !is_style_available)))) {
    match = MatchInstalledFonts(TT_NormalizeName(subst_name));
  }
  if (match.IsEmpty() && !base_font.has_value()) {
    if (!is_cjk) {
      if (!CheckSupportThirdPartFont(family, &pitch_family)) {
        is_italic = italic_angle != 0;
        // When `skip_font_enumeration_` is true (version 2), CFX_FontMapper
        // relies on `MapFont()` to handle font matching with the correct
        // weight. Don't reset weight here as it would break bold/light font
        // variants.
        if (!SkipFontEnumeration()) {
          weight = old_weight;
        }
      }
      if (IsNarrowFontName(subst_name)) {
        family = kNarrowFamily;
      }
    } else {
      subst_font->SetSubstCJK(true);
      if (nStyle) {
        subst_font->SetWeightCJK(nStyle ? weight : pdfium::kFontWeightNormal);
      }
      if (FontStyleIsItalic(nStyle)) {
        subst_font->SetItalicCJK(true);
      }
    }
    if (FontStyleIsItalic(flags)) {
      is_italic = true;
    }
  } else {
    italic_angle = 0;
    if (nStyle == pdfium::kFontStyleNormal) {
      weight = pdfium::kFontWeightNormal;
    }
    if (!match.IsEmpty()) {
      family = match;
    }
    if (base_font.has_value()) {
      base_font = AdjustBaseFontForStyle(*base_font, nStyle);
      family = CFX_StandardFont::GetCanonicalFontName(*base_font);
    }
  }
  bool mapped_handle = false;
  std::optional<ExternalFaceData> mapped_face_data = WithSystemFontInfo(
      [this, weight, is_italic, Charset, pitch_family, &family, &subst_name,
       &mapped_handle](const SystemFontInfoSnapshot& snapshot) {
        SystemFontInfoIface* const font_info = snapshot.font_info.get();
        if (!font_info) {
          return std::optional<ExternalFaceData>();
        }
        void* font_handle = font_info->MapFont(this, weight, is_italic, Charset,
                                               pitch_family, family);
        if (!font_handle) {
          return std::optional<ExternalFaceData>();
        }
        mapped_handle = true;
        return LoadExternalFaceData(snapshot, font_handle, subst_name, weight,
                                    is_italic, Charset);
      });
  if (mapped_handle) {
    return mapped_face_data.has_value()
               ? CreateExternalSubstFace(std::move(mapped_face_data).value(),
                                         weight, is_italic, italic_angle,
                                         subst_font)
               : nullptr;
  }

  if (is_cjk) {
    is_italic = italic_angle != 0;
    weight = old_weight;
  }
  if (!match.IsEmpty()) {
    bool matched_handle = false;
    std::optional<ExternalFaceData> matched_face_data = WithSystemFontInfo(
        [this, &match, &subst_name, weight, is_italic, Charset,
         &matched_handle](const SystemFontInfoSnapshot& snapshot) {
          SystemFontInfoIface* const font_info = snapshot.font_info.get();
          if (!font_info) {
            return std::optional<ExternalFaceData>();
          }
          void* font_handle = font_info->GetFont(match);
          if (!font_handle) {
            return std::optional<ExternalFaceData>();
          }
          matched_handle = true;
          return LoadExternalFaceData(snapshot, font_handle, subst_name, weight,
                                      is_italic, Charset);
        });
    if (!matched_handle) {
      return UseInternalSubst(base_font, old_weight, italic_angle, pitch_family,
                              subst_font);
    }
    return matched_face_data.has_value()
               ? CreateExternalSubstFace(std::move(matched_face_data).value(),
                                         weight, is_italic, italic_angle,
                                         subst_font)
               : nullptr;
  }

  if (Charset == FX_Charset::kSymbol) {
#if !BUILDFLAG(IS_WIN)
    if (subst_name == "Symbol") {
      subst_font->SetFamily("Chrome Symbol");
      subst_font->SetCharset(FX_Charset::kSymbol);
      return UseInternalSubst(CFX_StandardFont::kSymbol, old_weight,
                              italic_angle, pitch_family, subst_font);
    }
#endif
    return FindSubstFace(family, is_truetype,
                         flags & ~pdfium::kFontStyleSymbolic, weight,
                         italic_angle, FX_CodePage::kDefANSI, subst_font);
  }

  if (Charset == FX_Charset::kANSI) {
    return UseInternalSubst(base_font, old_weight, italic_angle, pitch_family,
                            subst_font);
  }

  ByteString fallback_face_name;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it =
        std::ranges::find_if(face_array_, [Charset](const FaceData& face) {
          return face.charset == static_cast<uint32_t>(Charset);
        });
    if (it != face_array_.end()) {
      fallback_face_name = it->name;
    }
  }
  if (fallback_face_name.IsEmpty()) {
    return UseInternalSubst(base_font, old_weight, italic_angle, pitch_family,
                            subst_font);
  }
  std::optional<ExternalFaceData> fallback_face_data = WithSystemFontInfo(
      [this, &fallback_face_name, &subst_name, weight, is_italic,
       Charset](const SystemFontInfoSnapshot& snapshot) {
        SystemFontInfoIface* const font_info = snapshot.font_info.get();
        if (!font_info) {
          return std::optional<ExternalFaceData>();
        }
        void* font_handle = font_info->GetFont(fallback_face_name);
        return font_handle
                   ? LoadExternalFaceData(snapshot, font_handle, subst_name,
                                          weight, is_italic, Charset)
                   : std::optional<ExternalFaceData>();
      });
  return fallback_face_data.has_value()
             ? CreateExternalSubstFace(std::move(fallback_face_data).value(),
                                       weight, is_italic, italic_angle,
                                       subst_font)
             : nullptr;
}

size_t CFX_FontMapper::GetFaceSize() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return face_array_.size();
}

ByteString CFX_FontMapper::GetFaceName(size_t index) const {
  std::lock_guard<std::mutex> lock(mutex_);
  CHECK_LT(index, face_array_.size());
  return face_array_[index].name;
}

bool CFX_FontMapper::HasInstalledFont(ByteStringView name) const {
  std::lock_guard<std::mutex> lock(mutex_);
  for (const auto& font : installed_ttfonts_) {
    if (font == name) {
      return true;
    }
  }
  return false;
}

bool CFX_FontMapper::HasLocalizedFont(ByteStringView name) const {
  std::lock_guard<std::mutex> lock(mutex_);
  for (const auto& fontPair : localized_ttfonts_) {
    if (fontPair.first == name) {
      return true;
    }
  }
  return false;
}

#if BUILDFLAG(IS_WIN)
std::optional<ByteString> CFX_FontMapper::InstalledFontNameStartingWith(
    const ByteString& name) const {
  std::lock_guard<std::mutex> lock(mutex_);
  for (const auto& thisname : installed_ttfonts_) {
    if (thisname.First(name.GetLength()) == name) {
      return thisname;
    }
  }
  return std::nullopt;
}

std::optional<ByteString> CFX_FontMapper::LocalizedFontNameStartingWith(
    const ByteString& name) const {
  std::lock_guard<std::mutex> lock(mutex_);
  for (const auto& thispair : localized_ttfonts_) {
    if (thispair.first.First(name.GetLength()) == name) {
      return thispair.second;
    }
  }
  return std::nullopt;
}
#endif  // BUILDFLAG(IS_WIN)

#ifdef PDF_ENABLE_XFA
uint64_t CFX_FontMapper::GetSystemFontInfoGeneration() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return font_info_generation_;
}

std::optional<ByteString> CFX_FontMapper::GetFaceNameForGeneration(
    size_t index,
    uint64_t expected_generation) const {
  std::lock_guard<std::mutex> lock(mutex_);
  if (font_info_generation_ != expected_generation ||
      index >= face_array_.size()) {
    return std::nullopt;
  }
  return face_array_[index].name;
}

RetainPtr<CFX_FontMapper::FontCacheEntry>
CFX_FontMapper::GetFontCacheEntryForIndex(size_t index,
                                          uint64_t expected_generation,
                                          bool retain_in_cache) {
#if !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  if (retain_in_cache) {
    CFX_ThreadFontContext::Get();
  }
#endif
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (font_info_generation_ != expected_generation ||
        index >= face_array_.size()) {
      return nullptr;
    }
    if (retain_in_cache) {
#if !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
      PurgeUnusedFontCacheEntries(&xfa_face_map_);
#endif
      auto it = xfa_face_map_.find(index);
      if (it != xfa_face_map_.end()) {
        return it->second;
      }
    }
  }

  return WithSystemFontInfo(
      [this, index, expected_generation, retain_in_cache](
          const SystemFontInfoSnapshot& snapshot) -> RetainPtr<FontCacheEntry> {
        if (snapshot.generation != expected_generation) {
          return nullptr;
        }
        SystemFontInfoIface* const font_info = snapshot.font_info.get();
        ByteString face_name;
        {
          std::lock_guard<std::mutex> lock(mutex_);
          if (font_info_generation_ != expected_generation ||
              index >= face_array_.size()) {
            return nullptr;
          }
          if (retain_in_cache) {
            auto it = xfa_face_map_.find(index);
            if (it != xfa_face_map_.end()) {
              return it->second;
            }
          }
          face_name = face_array_[index].name;
        }
        if (!font_info) {
          return nullptr;
        }

        FixedSizeDataVector<uint8_t> font_data;
        {
          void* font_handle = font_info->MapFont(
              this, 0, false, FX_Charset::kDefault, 0, face_name);
          if (!font_handle) {
            return nullptr;
          }
          ScopedFontDeleter scoped_font(font_info, font_handle);
          size_t required_size = font_info->GetFontData(
              font_handle, SystemFontInfoIface::kTableNone, {});
          if (required_size == 0) {
            return nullptr;
          }
          font_data = FixedSizeDataVector<uint8_t>::Uninit(required_size);
          size_t actual_size = font_info->GetFontData(
              font_handle, SystemFontInfoIface::kTableNone, font_data.span());
          if (actual_size != required_size) {
            return nullptr;
          }
        }

        std::lock_guard<std::mutex> lock(mutex_);
        if (font_info_generation_ != expected_generation) {
          return nullptr;
        }
        if (retain_in_cache) {
          auto it = xfa_face_map_.find(index);
          if (it != xfa_face_map_.end()) {
            return it->second;
          }
        }
        auto cache_entry =
            pdfium::MakeRetain<FontCacheEntry>(std::move(font_data));
        if (retain_in_cache && MakeSpaceInFontCacheMap(&xfa_face_map_)) {
          xfa_face_map_[index] = cache_entry;
        }
        return cache_entry;
      });
}
#endif  // PDF_ENABLE_XFA

RetainPtr<CFX_Face> CFX_FontMapper::GetCachedTTCFace(void* font_handle,
                                                     size_t ttc_size,
                                                     size_t data_size) {
  CachedFaceData face_data = WithSystemFontInfo(
      [this, font_handle, ttc_size,
       data_size](const SystemFontInfoSnapshot& snapshot) -> CachedFaceData {
        if (!snapshot.font_info) {
          return {};
        }
        return GetCachedTTCFaceData(snapshot, font_handle, ttc_size, data_size);
      });
  return GetOrCreateFaceForCurrentThread(std::move(face_data));
}

RetainPtr<CFX_Face> CFX_FontMapper::GetCachedFace(void* font_handle,
                                                  ByteString subst_name,
                                                  int weight,
                                                  bool is_italic,
                                                  size_t data_size) {
  CachedFaceData face_data = WithSystemFontInfo(
      [this, font_handle, subst_name = std::move(subst_name), weight, is_italic,
       data_size](
          const SystemFontInfoSnapshot& snapshot) mutable -> CachedFaceData {
        if (!snapshot.font_info) {
          return {};
        }
        return GetCachedFaceData(snapshot, font_handle, subst_name, weight,
                                 is_italic, data_size);
      });
  return GetOrCreateFaceForCurrentThread(std::move(face_data));
}

CFX_FontMapper::CachedFaceData CFX_FontMapper::GetCachedTTCFaceData(
    const SystemFontInfoSnapshot& snapshot,
    void* font_handle,
    size_t ttc_size,
    size_t data_size) {
  SystemFontInfoIface* const font_info = snapshot.font_info.get();
  DCHECK(font_info);
  CHECK_GE(ttc_size, data_size);
  uint32_t checksum = GetChecksumFromTT(font_info, font_handle);
  if (!IsSystemFontInfoGenerationCurrent(snapshot.generation)) {
    return {};
  }
  RetainPtr<FontCacheEntry> cache_entry =
      GetTTCFontCacheEntry(ttc_size, checksum);
  if (!cache_entry) {
    auto font_data = FixedSizeDataVector<uint8_t>::Uninit(ttc_size);
    size_t size = font_info->GetFontData(
        font_handle, SystemFontInfoIface::kTableTTCF, font_data.span());
    if (size != ttc_size) {
      return {};
    }
    if (!IsSystemFontInfoGenerationCurrent(snapshot.generation)) {
      return {};
    }

    cache_entry =
        AddTTCFontCacheEntry(ttc_size, checksum, std::move(font_data));
  }
  CHECK_EQ(ttc_size, cache_entry->FontStream()->span().size());
  size_t font_offset = ttc_size - data_size;
  uint32_t face_index =
      GetTTCIndex(cache_entry->FontStream()->span(), font_offset);
  return {std::move(cache_entry), face_index};
}

CFX_FontMapper::CachedFaceData CFX_FontMapper::GetCachedFaceData(
    const SystemFontInfoSnapshot& snapshot,
    void* font_handle,
    const ByteString& subst_name,
    int weight,
    bool is_italic,
    size_t data_size) {
  SystemFontInfoIface* const font_info = snapshot.font_info.get();
  DCHECK(font_info);
  if (!IsSystemFontInfoGenerationCurrent(snapshot.generation)) {
    return {};
  }
  RetainPtr<FontCacheEntry> cache_entry =
      GetFontCacheEntry(subst_name, weight, is_italic);
  if (!cache_entry) {
    auto font_data = FixedSizeDataVector<uint8_t>::Uninit(data_size);
    size_t size = font_info->GetFontData(
        font_handle, SystemFontInfoIface::kTableNone, font_data.span());
    if (size != data_size) {
      return {};
    }
    if (!IsSystemFontInfoGenerationCurrent(snapshot.generation)) {
      return {};
    }

    cache_entry =
        AddFontCacheEntry(subst_name, weight, is_italic, std::move(font_data));
  }
  return {std::move(cache_entry), 0};
}

RetainPtr<CFX_Face> CFX_FontMapper::GetOrCreateFaceForCurrentThread(
    CachedFaceData face_data) {
  if (!face_data.cache_entry) {
    return nullptr;
  }

  return CFX_ThreadFontContext::Get().GetOrCreateFace(
      face_data.cache_entry, face_data.cache_entry->FontStream(),
      face_data.face_index);
}

CFX_FontMapper::FontCacheEntry::FontCacheEntry(
    FixedSizeDataVector<uint8_t>&& data)
    : font_stream_(pdfium::MakeRetain<CFX_ReadOnlyFixedSizeDataVectorStream>(
          std::move(data))) {}

CFX_FontMapper::FontCacheEntry::~FontCacheEntry() = default;

RetainPtr<CFX_FontMapper::FontCacheEntry> CFX_FontMapper::GetFontCacheEntry(
    const ByteString& face_name,
    int weight,
    bool italic) {
#if !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  // A document may be closed on another serialized caller thread. Apply its
  // lazy external-face invalidation before checking which byte entries remain
  // in use.
  CFX_ThreadFontContext::Get();
#endif
  std::lock_guard<std::mutex> lock(mutex_);
#if !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  PurgeUnusedFontCacheEntries(&face_map_);
#endif
  auto it = face_map_.find({face_name, weight, italic});
  return it != face_map_.end() ? it->second : nullptr;
}

bool CFX_FontMapper::FontListLoadingForTesting() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return list_loading_;
}

size_t CFX_FontMapper::FontCacheEntryCountForTesting() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return face_map_.size();
}

size_t CFX_FontMapper::TTCFontCacheEntryCountForTesting() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return ttc_face_map_.size();
}

#ifdef PDF_ENABLE_XFA
size_t CFX_FontMapper::XFAFontCacheEntryCountForTesting() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return xfa_face_map_.size();
}
#endif

RetainPtr<CFX_FontMapper::FontCacheEntry> CFX_FontMapper::AddFontCacheEntry(
    const ByteString& face_name,
    int weight,
    bool italic,
    FixedSizeDataVector<uint8_t> data) {
  std::lock_guard<std::mutex> lock(mutex_);
  auto key = std::make_tuple(face_name, weight, italic);
  auto it = face_map_.find(key);
  if (it != face_map_.end()) {
    return it->second;
  }
  auto cache_entry = pdfium::MakeRetain<FontCacheEntry>(std::move(data));
  if (MakeSpaceInFontCacheMap(&face_map_)) {
    face_map_[std::move(key)] = cache_entry;
  }
  return cache_entry;
}

RetainPtr<CFX_FontMapper::FontCacheEntry> CFX_FontMapper::GetTTCFontCacheEntry(
    size_t ttc_size,
    uint32_t checksum) {
#if !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  CFX_ThreadFontContext::Get();
#endif
  std::lock_guard<std::mutex> lock(mutex_);
#if !defined(PDF_ENABLE_INDEPENDENT_DOCUMENT_THREADS)
  PurgeUnusedFontCacheEntries(&ttc_face_map_);
#endif
  auto it = ttc_face_map_.find({ttc_size, checksum});
  return it != ttc_face_map_.end() ? it->second : nullptr;
}

RetainPtr<CFX_FontMapper::FontCacheEntry> CFX_FontMapper::AddTTCFontCacheEntry(
    size_t ttc_size,
    uint32_t checksum,
    FixedSizeDataVector<uint8_t> data) {
  std::lock_guard<std::mutex> lock(mutex_);
  auto key = std::make_tuple(ttc_size, checksum);
  auto it = ttc_face_map_.find(key);
  if (it != ttc_face_map_.end()) {
    return it->second;
  }
  auto new_entry = pdfium::MakeRetain<FontCacheEntry>(std::move(data));
  if (MakeSpaceInFontCacheMap(&ttc_face_map_)) {
    ttc_face_map_[std::move(key)] = new_entry;
  }
  return new_entry;
}
