// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/parser/cpdf_pieceinfo.h"

CPDF_PieceInfo::CPDF_PieceInfo() = default;
CPDF_PieceInfo::~CPDF_PieceInfo() = default;

std::vector<ByteString> CPDF_PieceInfo::ListApplicationNames() {
  return dict_->GetKeys();
}

bool CPDF_PieceInfo::GetPieceInfoDictFromDocument(CPDF_Document* doc) {
  RetainPtr<CPDF_Dictionary> root = doc->GetMutableRoot();
  RetainPtr<CPDF_Dictionary> piece_info_dict =
      root->GetMutableDictFor("PieceInfo");
  if (piece_info_dict) {
    dict_ = piece_info_dict;
    return true;
  }
  return false;
}

bool CPDF_PieceInfo::IsApplicationNamePresent(ByteString application_name) {
  if (!dict_) {
    return false;
  }
  std::vector<ByteString> vec = ListApplicationNames();
  return std::find(vec.begin(), vec.end(), application_name) != vec.end();
}

ByteString CPDF_PieceInfo::GetLastModifiedDate(ByteString application_name) {
  if (!dict_) {
    return "";
  }
  if (!IsApplicationNamePresent(application_name)) {
    return "";
  }
  auto application_dict = dict_->GetDictFor(ByteStringView(application_name));
  return application_dict->GetByteStringFor("LastModified", "");
}
