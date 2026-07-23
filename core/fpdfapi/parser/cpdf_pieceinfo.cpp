// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/parser/cpdf_pieceinfo.h"

#include "core/fxcrt/ptr_util.h"

CPDF_PieceInfo::CPDF_PieceInfo(RetainPtr<const CPDF_Dictionary> dict)
    : dict_(dict) {}

CPDF_PieceInfo::~CPDF_PieceInfo() = default;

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
  return dict_.KeyExist(application_name) : false;
}

ByteString CPDF_PieceInfo::GetLastModifiedDate(
    ByteStringView application_name) const {
  auto application_dict = dict_->GetDictFor(application_name);
  return application_dict->GetByteStringFor("LastModified", "");
}
