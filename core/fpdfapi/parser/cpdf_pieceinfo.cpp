// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfapi/parser/cpdf_pieceinfo.h"

#include "core/fpdfapi/parser/cpdf_document.h"
#include "core/fxcrt/ptr_util.h"

CPDF_PieceInfo::CPDF_PieceInfo(RetainPtr<const CPDF_Dictionary> dict)
    : dict_(dict) {}

CPDF_PieceInfo::~CPDF_PieceInfo() = default;

// static
std::unique_ptr<CPDF_PieceInfo> CPDF_PieceInfo::CreateFromDocument(
    CPDF_Document* doc) {
  const CPDF_Dictionary* info = doc->GetRoot()->GetDictFor("PieceInfo");
  return info ? pdfium::WrapUnique(new CPDF_PieceInfo(pdfium::WrapRetain(info)))
              : nullptr;
}

bool CPDF_PieceInfo::IsApplicationNamePresent(
    ByteStringView application_name) const {
  return dict_->KeyExist(application_name);
}

ByteString CPDF_PieceInfo::GetLastModifiedDate(
    ByteStringView application_name) const {
  return dict_->GetDictFor(application_name)
      ->GetByteStringFor("LastModified", "");
}

ByteString CPDF_PieceInfo::GetStringFromKey(ByteStringView application_name,
                                            ByteStringView key) const {
  const CPDF_Dictionary* private_dict =
      dict_->GetDictFor(application_name)->GetDictFor("Private");
  return private_dict ? private_dict->GetByteStringFor(key, "") : "";
}

int CPDF_PieceInfo::GetIntFromKey(ByteStringView application_name,
                                  ByteStringView key) const {
  const CPDF_Dictionary* private_dict =
      dict_->GetDictFor(application_name)->GetDictFor("Private");
  return private_dict ? private_dict->GetIntegerFor(key, 0) : 0;
}

bool CPDF_PieceInfo::GetBoolFromKey(ByteStringView application_name,
                                    ByteStringView key) const {
  const CPDF_Dictionary* private_dict =
      dict_->GetDictFor(application_name)->GetDictFor("Private");
  return private_dict && private_dict->GetBooleanFor(key, false);
}
