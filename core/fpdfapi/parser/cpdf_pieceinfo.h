#ifndef CORE_FPDFAPI_PARSER_CPDF_PIECEINFO_H_
#define CORE_FPDFAPI_PARSER_CPDF_PIECEINFO_H_

#include <optional>

#include "core/fpdfapi/parser/cpdf_dictionary.h"
#include "core/fxcrt/bytestring.h"
#include "core/fxcrt/retain_ptr.h"
#include "cpdf_dictionary.h"
#include "cpdf_document.h"

class CPDF_PieceInfo {
 public:
  CPDF_PieceInfo();
  ~CPDF_PieceInfo();
  bool GetPieceInfoDictFromRoot(CPDF_Document* doc);
  bool ApplicationNamePresent(ByteString application_name);
  ByteString GetLastModifiedDate(ByteString application_name);

 private:
  std::vector<ByteString> ListApplicationNames();
  RetainPtr<CPDF_Dictionary> dict_;
};

#endif  // CORE_FPDFAPI_PARSER_CPDF_PIECEINFO_H_
