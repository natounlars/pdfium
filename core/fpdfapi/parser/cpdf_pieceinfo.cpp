// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/parser/cpdf_pieceinfo.h"

#include "core/fxcrt/ptr_util.h"

CPDF_PieceInfo::CPDF_PieceInfo(RetainPtr<const CPDF_Dictionary> dict)
    : dict_(dict) {}

CPDF_PieceInfo::~CPDF_PieceInfo() = default;

std::vector<ByteString> CPDF_PieceInfo::ListApplicationNames() const {
  return dict_->GetKeys();
}

// static
std::unique_ptr<CPDF_PieceInfo> CPDF_PieceInfo::CreateFromDocument(
    CPDF_Document* doc) {
  const CPDF_Dictionary* root = doc->GetRoot();
  const CPDF_Dictionary* info = root->GetDictFor("PieceInfo");
  return info ? pdfium::WrapUnique(new CPDF_PieceInfo(pdfium::WrapRetain(info)))
              : nullptr;
}

bool CPDF_PieceInfo::IsApplicationNamePresent(
    ByteStringView application_name) const {
  if (!dict_) {
    return false;
  }
  std::vector<ByteString> vec = ListApplicationNames();
  return std::find(vec.begin(), vec.end(), application_name) != vec.end();
}

ByteString CPDF_PieceInfo::GetLastModifiedDate(
    ByteStringView application_name) const {
  if (!dict_) {
    return "";
  }
  auto application_dict = dict_->GetDictFor(application_name);
  return application_dict->GetByteStringFor("LastModified", "");
}
