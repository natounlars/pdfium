#ifndef CORE_FPDFAPI_PARSER_CPDF_PIECEINFO_H_
#define CORE_FPDFAPI_PARSER_CPDF_PIECEINFO_H_

#include "core/fpdfapi/parser/cpdf_dictionary.h"
#include "core/fpdfapi/parser/cpdf_document.h"
#include "core/fxcrt/bytestring.h"
#include "core/fxcrt/retain_ptr.h"

class CPDF_PieceInfo {
 public:
  CPDF_PieceInfo();
  ~CPDF_PieceInfo();
  bool GetPieceInfoDictFromDocument(CPDF_Document* doc);
  bool IsApplicationNamePresent(ByteString application_name);
  ByteString GetLastModifiedDate(ByteString application_name);

 private:
  std::vector<ByteString> ListApplicationNames();
  RetainPtr<CPDF_Dictionary> dict_;
};

#endif  // CORE_FPDFAPI_PARSER_CPDF_PIECEINFO_H_
