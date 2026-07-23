// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FPDFAPI_PARSER_CPDF_PIECEINFO_H_
#define CORE_FPDFAPI_PARSER_CPDF_PIECEINFO_H_

#include <vector>

#include "core/fpdfapi/parser/cpdf_dictionary.h"
#include "core/fpdfapi/parser/cpdf_document.h"
#include "core/fxcrt/bytestring.h"
#include "core/fxcrt/retain_ptr.h"

class CPDF_Document;

class CPDF_PieceInfo {
 public:
  CPDF_PieceInfo();
  ~CPDF_PieceInfo();

  // Returns if the dict_ was successfully set to the PieceInfo dict in doc.
  bool GetPieceInfoDictFromDocument(CPDF_Document* doc);
  bool IsApplicationNamePresent(ByteString application_name);
  ByteString GetLastModifiedDate(ByteString application_name);

 private:
  std::vector<ByteString> ListApplicationNames();
  RetainPtr<const CPDF_Dictionary> dict_;
};

#endif  // CORE_FPDFAPI_PARSER_CPDF_PIECEINFO_H_
