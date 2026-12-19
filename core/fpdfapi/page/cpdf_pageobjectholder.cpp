// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "core/fpdfapi/page/cpdf_pageobjectholder.h"

#include <algorithm>
#include <utility>

#include "constants/transparency.h"
#include "core/fpdfapi/page/cpdf_allstates.h"
#include "core/fpdfapi/page/cpdf_contentparser.h"
#include "core/fpdfapi/page/cpdf_pageobject.h"
#include "core/fpdfapi/page/cpdf_streamparser.h"
#include "core/fpdfapi/parser/cpdf_dictionary.h"
#include "core/fpdfapi/parser/cpdf_document.h"
#include "core/fxcrt/check.h"
#include "core/fxcrt/check_op.h"
#include "core/fxcrt/containers/unique_ptr_adapters.h"
#include "core/fxcrt/fx_extension.h"
#include "core/fxcrt/numerics/safe_conversions.h"
#include "core/fxcrt/stl_util.h"

namespace {

// Parses `data` and summarizes its graphics state save/restore operators.
// Returns std::nullopt if `data` contains no operators.
std::optional<CPDF_PageObjectHolder::StreamGraphicsState>
ParseStreamGraphicsState(pdfium::span<const uint8_t> data) {
  std::optional<CPDF_PageObjectHolder::StreamGraphicsState> state;
  CPDF_StreamParser parser(data);
  while (true) {
    CPDF_StreamParser::ElementType type = parser.ParseNextElement();
    if (type == CPDF_StreamParser::ElementType::kEndOfData) {
      break;
    }

    if (type == CPDF_StreamParser::ElementType::kKeyword) {
      if (!state.has_value()) {
        state.emplace();
      }
      CPDF_PageObjectHolder::RecordGraphicsStateOperator(parser.GetWord(),
                                                         state.value());
    }
  }

  return state;
}

}  // namespace

bool GraphicsData::operator<(const GraphicsData& other) const {
  if (!FXSYS_SafeEQ(fillAlpha, other.fillAlpha)) {
    return FXSYS_SafeLT(fillAlpha, other.fillAlpha);
  }
  if (!FXSYS_SafeEQ(strokeAlpha, other.strokeAlpha)) {
    return FXSYS_SafeLT(strokeAlpha, other.strokeAlpha);
  }
  return blendType < other.blendType;
}

bool FontData::operator<(const FontData& other) const {
  if (baseFont != other.baseFont) {
    return baseFont < other.baseFont;
  }
  return type < other.type;
}

// static
void CPDF_PageObjectHolder::RecordGraphicsStateOperator(
    ByteStringView op,
    StreamGraphicsState& state) {
  if (op == "q") {
    ++state.unmatched_saves;
  } else if (op == "Q") {
    if (state.unmatched_saves > 0) {
      --state.unmatched_saves;
    } else {
      ++state.unmatched_restores;
    }
  } else if (state.unmatched_saves == 0) {
    state.max_unmatched_restores_at_bottom_op = state.unmatched_restores;
  }
}

CPDF_PageObjectHolder::CPDF_PageObjectHolder(
    CPDF_Document* doc,
    RetainPtr<CPDF_Dictionary> dict,
    RetainPtr<CPDF_Dictionary> pPageResources,
    RetainPtr<CPDF_Dictionary> pResources)
    : page_resources_(std::move(pPageResources)),
      resources_(std::move(pResources)),
      dict_(std::move(dict)),
      document_(doc) {
  DCHECK(dict_);
}

CPDF_PageObjectHolder::~CPDF_PageObjectHolder() = default;

bool CPDF_PageObjectHolder::IsPage() const {
  return false;
}

void CPDF_PageObjectHolder::StartParse(
    std::unique_ptr<CPDF_ContentParser> pParser) {
  DCHECK_EQ(parse_state_, ParseState::kNotParsed);
  parser_ = std::move(pParser);
  parse_state_ = ParseState::kParsing;
}

void CPDF_PageObjectHolder::ContinueParse(PauseIndicatorIface* pPause) {
  if (parse_state_ == ParseState::kParsed) {
    return;
  }

  DCHECK_EQ(parse_state_, ParseState::kParsing);
  if (parser_->Continue(pPause)) {
    return;
  }

  parse_state_ = ParseState::kParsed;
  document_->IncrementParsedPageCount();
  all_ctms_ = parser_->TakeAllCTMs();
  stream_graphics_states_ = parser_->TakeStreamGraphicsStates();

  parser_.reset();
}

void CPDF_PageObjectHolder::AddImageMaskBoundingBox(const CFX_FloatRect& box) {
  mask_bounding_boxes_.push_back(box);
}

std::set<int32_t> CPDF_PageObjectHolder::TakeDirtyStreams() {
  auto dirty_streams = std::move(dirty_streams_);
  dirty_streams_.clear();
  return dirty_streams;
}

std::optional<ByteString> CPDF_PageObjectHolder::GraphicsMapSearch(
    const GraphicsData& gd) {
  auto it = graphics_map_.find(gd);
  if (it == graphics_map_.end()) {
    return std::nullopt;
  }

  return it->second;
}

void CPDF_PageObjectHolder::GraphicsMapInsert(const GraphicsData& gd,
                                              const ByteString& str) {
  graphics_map_[gd] = str;
}

std::optional<ByteString> CPDF_PageObjectHolder::FontsMapSearch(
    const FontData& fd) {
  auto it = fonts_map_.find(fd);
  if (it == fonts_map_.end()) {
    return std::nullopt;
  }

  return it->second;
}

void CPDF_PageObjectHolder::FontsMapInsert(const FontData& fd,
                                           const ByteString& str) {
  fonts_map_[fd] = str;
}

CFX_Matrix CPDF_PageObjectHolder::GetCTMAtBeginningOfStream(int32_t stream) {
  CHECK(stream >= 0 || stream == CPDF_PageObject::kNoContentStream);

  if (stream == 0 || all_ctms_.empty()) {
    return CFX_Matrix();
  }

  if (stream == CPDF_PageObject::kNoContentStream) {
    return all_ctms_.rbegin()->second;
  }

  // For all other cases, CTM at beginning of `stream` is the same value as CTM
  // at the end of the previous stream.
  return GetCTMAtEndOfStream(stream - 1);
}

CFX_Matrix CPDF_PageObjectHolder::GetCTMAtEndOfStream(int32_t stream) {
  // This code should never need to calculate the CTM for the end of
  // `CPDF_PageObject::kNoContentStream`, which uses a negative sentinel value.
  // All other streams have a non-negative index.
  CHECK_GE(stream, 0);

  if (all_ctms_.empty()) {
    return CFX_Matrix();
  }

  const auto it = all_ctms_.lower_bound(stream);
  return it != all_ctms_.end() ? it->second : all_ctms_.rbegin()->second;
}

size_t CPDF_PageObjectHolder::GetLeadingGraphicsStateSaveCount() const {
  size_t required_saves = 0;
  size_t unmatched_saves = 0;
  size_t unmatched_restores = 0;
  for (const auto& [stream, state] : stream_graphics_states_) {
    if (state.max_unmatched_restores_at_bottom_op.has_value()) {
      const size_t restore_depth =
          state.max_unmatched_restores_at_bottom_op.value();
      if (unmatched_saves <= restore_depth) {
        // After earlier streams, an initial depth `k` produces
        // `max(0, k - unmatched_restores) + unmatched_saves`. Keep this
        // greater than `restore_depth` so no non-"q"/"Q" operator in this
        // stream runs at depth 0.
        const size_t stream_required_saves =
            unmatched_restores + (restore_depth - unmatched_saves) + 1;
        required_saves = std::max(required_saves, stream_required_saves);
      }
    }

    if (unmatched_saves >= state.unmatched_restores) {
      unmatched_saves -= state.unmatched_restores;
      unmatched_saves += state.unmatched_saves;
    } else {
      unmatched_restores += state.unmatched_restores - unmatched_saves;
      unmatched_saves = state.unmatched_saves;
    }
  }
  return required_saves;
}

size_t CPDF_PageObjectHolder::GetUnmatchedGraphicsStateSaveCount() const {
  size_t q_count = 0;
  for (const auto& [stream, state] : stream_graphics_states_) {
    // Clamp at 0 to ignore excess "Q" operators when the stack is empty.
    if (q_count > state.unmatched_restores) {
      q_count -= state.unmatched_restores;
    } else {
      q_count = 0;
    }
    q_count += state.unmatched_saves;
  }
  return q_count;
}

void CPDF_PageObjectHolder::OnGraphicsStateSaveStreamPrepended(
    size_t save_count) {
  CHECK_GT(save_count, 0u);
  // Prepending a stream at index 0 shifts all existing stream indices by 1.
  if (!all_ctms_.empty()) {
    CTMMap updated_ctms;
    updated_ctms[0] = CFX_Matrix();
    for (const auto& [stream, ctm] : all_ctms_) {
      updated_ctms[stream + 1] = ctm;
    }
    all_ctms_ = std::move(updated_ctms);
  }

  StreamGraphicsStateMap updated_states;
  updated_states[0] = {.unmatched_saves = save_count};
  for (const auto& [stream, state] : stream_graphics_states_) {
    updated_states[stream + 1] = state;
  }
  stream_graphics_states_ = std::move(updated_states);
}

void CPDF_PageObjectHolder::OnGraphicsStateRestoreStreamAppended(
    int32_t stream) {
  CHECK_GT(stream, 0);
  if (!all_ctms_.empty()) {
    all_ctms_[stream - 1] = all_ctms_.rbegin()->second;
    all_ctms_[stream] = CFX_Matrix();
  }
}

void CPDF_PageObjectHolder::OnStreamGenerated(
    int32_t stream,
    pdfium::span<const uint8_t> data) {
  CHECK_GE(stream, 0);

  std::optional<StreamGraphicsState> state = ParseStreamGraphicsState(data);
  if (state.has_value()) {
    stream_graphics_states_[stream] = state.value();
  } else {
    stream_graphics_states_.erase(stream);
  }
}

void CPDF_PageObjectHolder::OnStreamsRemoved(
    const std::map<size_t, size_t>& stream_index_mapping) {
  if (!all_ctms_.empty()) {
    CTMMap updated_ctms;
    for (const auto& [old_index, new_index] : stream_index_mapping) {
      auto it = all_ctms_.find(pdfium::checked_cast<int32_t>(old_index));
      if (it != all_ctms_.end()) {
        updated_ctms[pdfium::checked_cast<int32_t>(new_index)] = it->second;
      }
    }
    if (!updated_ctms.empty()) {
      // Preserve the invariant that `all_ctms_` has an entry at index 0 when
      // non-empty, since any removed stream before index 0 left the CTM as
      // identity.
      updated_ctms.try_emplace(0);
    }
    all_ctms_ = std::move(updated_ctms);
  }

  StreamGraphicsStateMap updated_states;
  for (const auto& [old_index, new_index] : stream_index_mapping) {
    auto it =
        stream_graphics_states_.find(pdfium::checked_cast<int32_t>(old_index));
    if (it != stream_graphics_states_.end()) {
      updated_states[pdfium::checked_cast<int32_t>(new_index)] = it->second;
    }
  }
  stream_graphics_states_ = std::move(updated_states);
}

void CPDF_PageObjectHolder::LoadTransparencyInfo() {
  RetainPtr<const CPDF_Dictionary> pGroup = dict_->GetDictFor("Group");
  if (!pGroup) {
    return;
  }

  if (pGroup->GetByteStringFor(pdfium::transparency::kGroupSubType) !=
      pdfium::transparency::kTransparency) {
    return;
  }
  transparency_.SetGroup();
  if (pGroup->GetIntegerFor(pdfium::transparency::kI)) {
    transparency_.SetIsolated();
  }
}

size_t CPDF_PageObjectHolder::GetActivePageObjectCount() const {
  size_t count = 0;
  for (const auto& page_object : page_object_list_) {
    if (page_object->IsActive()) {
      ++count;
    }
  }
  return count;
}

CPDF_PageObject* CPDF_PageObjectHolder::GetPageObjectByIndex(
    size_t index) const {
  return fxcrt::IndexInBounds(page_object_list_, index)
             ? page_object_list_[index].get()
             : nullptr;
}

void CPDF_PageObjectHolder::AppendPageObject(
    std::unique_ptr<CPDF_PageObject> pPageObj) {
  CHECK(pPageObj);
  page_object_list_.push_back(std::move(pPageObj));
}

bool CPDF_PageObjectHolder::InsertPageObjectAtIndex(
    size_t index,
    std::unique_ptr<CPDF_PageObject> page_obj) {
  CHECK(page_obj);
  if (index > page_object_list_.size()) {
    return false;
  }

  // Adopt the neighbor's content stream so GenerateContent() rewrites it with
  // `page_obj` at the requested position. Otherwise a streamless object is
  // appended to /Contents in a new stream and `index` is lost on save.
  if (index < page_object_list_.size() &&
      page_obj->GetContentStream() == CPDF_PageObject::kNoContentStream) {
    int32_t stream = page_object_list_[index]->GetContentStream();
    if (stream != CPDF_PageObject::kNoContentStream) {
      page_obj->SetContentStream(stream);
      dirty_streams_.insert(stream);
    }
  }

  // Unsafe, but the compiler will not complain, because
  // std::deque::iterator::operator++() has not been marked as unsafe yet.
  page_object_list_.insert(UNSAFE_TODO(page_object_list_.begin() + index),
                           std::move(page_obj));
  return true;
}

std::unique_ptr<CPDF_PageObject> CPDF_PageObjectHolder::RemovePageObject(
    CPDF_PageObject* pPageObj) {
  auto it = std::ranges::find_if(page_object_list_,
                                 pdfium::MatchesUniquePtr(pPageObj));
  if (it == std::end(page_object_list_)) {
    return nullptr;
  }

  std::unique_ptr<CPDF_PageObject> result = std::move(*it);
  page_object_list_.erase(it);

  int32_t content_stream = pPageObj->GetContentStream();
  if (content_stream >= 0) {
    dirty_streams_.insert(content_stream);
  }

  return result;
}

bool CPDF_PageObjectHolder::ErasePageObjectAtIndex(size_t index) {
  if (index >= page_object_list_.size()) {
    return false;
  }

  // Unsafe, but the compiler will not complain, because
  // std::deque::iterator::operator++() has not been marked as unsafe yet.
  page_object_list_.erase(UNSAFE_TODO(page_object_list_.begin() + index));
  return true;
}
