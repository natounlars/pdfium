// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FPDFAPI_PARSER_CPDF_PIECEINFO_H_
#define CORE_FPDFAPI_PARSER_CPDF_PIECEINFO_H_

#include <memory>
#include <vector>

#include "core/fpdfapi/parser/cpdf_dictionary.h"
#include "core/fpdfapi/parser/cpdf_document.h"
#include "core/fxcrt/bytestring.h"
#include "core/fxcrt/retain_ptr.h"

class CPDF_Document;

class CPDF_PieceInfo {
 public:
  static std::unique_ptr<CPDF_PieceInfo> CreateFromDocument(CPDF_Document* doc);
  ~CPDF_PieceInfo();

  bool IsApplicationNamePresent(ByteStringView application_name) const;
  ByteString GetLastModifiedDate(ByteStringView application_name) const;
  ByteString GetStringFromKey(ByteStringView application_name,
                              ByteStringView key) const;
  int GetIntFromKey(ByteStringView application_name, ByteStringView key) const;
  bool GetBoolFromKey(ByteStringView application_name,
                      ByteStringView key) const;

 private:
  CPDF_PieceInfo(RetainPtr<const CPDF_Dictionary> dict);

  RetainPtr<const CPDF_Dictionary> dict_;
};

#endif  // CORE_FPDFAPI_PARSER_CPDF_PIECEINFO_H_
