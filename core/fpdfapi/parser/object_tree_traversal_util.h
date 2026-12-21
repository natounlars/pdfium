// Copyright 2023 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FPDFAPI_PARSER_OBJECT_TREE_TRAVERSAL_UTIL_H_
#define CORE_FPDFAPI_PARSER_OBJECT_TREE_TRAVERSAL_UTIL_H_

#include <stdint.h>

#include <set>
#include <vector>

#include "core/fpdfapi/parser/tree_traversal_util.h"

class CPDF_Document;

struct PdfReferenceGraph {
  std::vector<pdfium::NodeId> roots;
  pdfium::AdjacencyMap adj;
};

// Traverses the PDF object hierarchy in `document` and returns the extracted
// reference graph without reference count analysis or cycle pruning.
PdfReferenceGraph BuildPdfReferenceGraphForTesting(
    const CPDF_Document* document);

// Traverses `document` starting with its trailer, if it has one, and also from
// the catalog if not reached from the trailer. The traversal avoids cycles.
// Returns all the PDF objects (not CPDF_Objects) the traversal reached as a set
// of object numbers.
std::set<uint32_t> GetObjectsWithReferences(const CPDF_Document* document);

#endif  // CORE_FPDFAPI_PARSER_OBJECT_TREE_TRAVERSAL_UTIL_H_
