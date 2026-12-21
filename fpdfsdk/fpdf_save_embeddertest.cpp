// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <stdint.h>

#include <algorithm>
#include <array>
#include <iterator>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/fpdfapi/parser/cpdf_dictionary.h"
#include "core/fpdfapi/parser/cpdf_document.h"
#include "core/fpdfapi/parser/cpdf_object.h"
#include "core/fpdfapi/parser/cpdf_parser.h"
#include "core/fpdfapi/parser/object_tree_traversal_util.h"
#include "core/fxcrt/containers/contains.h"
#include "core/fxcrt/fx_coordinates.h"
#include "core/fxcrt/fx_extension.h"
#include "core/fxcrt/fx_string.h"
#include "core/fxcrt/fx_system.h"
#include "core/fxcrt/retain_ptr.h"
#include "core/fxcrt/span.h"
#include "fpdfsdk/cpdfsdk_helpers.h"
#include "public/cpp/fpdf_scopers.h"
#include "public/fpdf_edit.h"
#include "public/fpdf_ppo.h"
#include "public/fpdf_save.h"
#include "public/fpdf_structtree.h"
#include "public/fpdf_text.h"
#include "public/fpdfview.h"
#include "testing/embedder_test.h"
#include "testing/fx_string_testhelpers.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "testing/utils/file_util.h"
#include "testing/utils/path_service.h"

using testing::Contains;
using testing::ElementsAre;
using testing::ElementsAreArray;
using testing::Ge;
using testing::HasSubstr;
using testing::IsSupersetOf;
using testing::Not;
using testing::StartsWith;

namespace {

std::vector<uint32_t> GetDefinedObjectNumbers(std::string_view data) {
  static constexpr std::string_view kObjectStart = " 0 obj\r\n";
  std::vector<uint32_t> object_numbers;
  for (size_t pos = data.find(kObjectStart); pos != std::string_view::npos;
       pos = data.find(kObjectStart, pos + 1)) {
    size_t first_digit = pos;
    while (first_digit > 0 && FXSYS_IsDecimalDigit(data[first_digit - 1])) {
      --first_digit;
    }
    const std::string digits(data.substr(first_digit, pos - first_digit));
    object_numbers.push_back(FXSYS_atoui(digits.c_str()));
  }
  return object_numbers;
}

// Returns the numbers of the objects that exist in `doc`.
std::vector<uint32_t> GetObjectNumbers(CPDF_Document* doc) {
  std::vector<uint32_t> object_numbers;
  for (uint32_t objnum = 1; objnum <= doc->GetLastObjNum(); ++objnum) {
    if (doc->GetOrParseIndirectObject(objnum)) {
      object_numbers.push_back(objnum);
    }
  }
  return object_numbers;
}

// Checks that every object in `saved_document` numbered `first_objnum` or
// higher is referenced.
void VerifyNoUnreferencedObjects(FPDF_DOCUMENT saved_document,
                                 uint32_t first_objnum = 1) {
  CPDF_Document* doc = CPDFDocumentFromFPDFDocument(saved_document);
  ASSERT_TRUE(doc);
  const std::vector<uint32_t> object_numbers = GetObjectNumbers(doc);
  const std::set<uint32_t> referenced_objects = GetObjectsWithReferences(doc);
  for (uint32_t objnum : object_numbers) {
    if (objnum >= first_objnum) {
      EXPECT_TRUE(pdfium::Contains(referenced_objects, objnum))
          << "Object " << objnum << " is unreferenced.";
    }
  }
}

// Checks that /Size in the trailer of `saved_document` is one more than its
// last object number.
void VerifyTrailerSize(FPDF_DOCUMENT saved_document) {
  CPDF_Document* doc = CPDFDocumentFromFPDFDocument(saved_document);
  ASSERT_TRUE(doc);
  const std::vector<uint32_t> object_numbers = GetObjectNumbers(doc);
  ASSERT_FALSE(object_numbers.empty());
  const CPDF_Dictionary* trailer = doc->GetParser()->GetTrailer();
  ASSERT_TRUE(trailer);
  EXPECT_EQ(object_numbers.back() + 1,
            static_cast<uint32_t>(trailer->GetIntegerFor("Size")));
}

// Adds a page with a text object to `document` at `page_index`.
void AddPageWithText(FPDF_DOCUMENT document, int page_index) {
  ScopedFPDFPage page(FPDFPage_New(document, page_index, 200, 200));
  ASSERT_TRUE(page);
  ScopedFPDFPageObject text_object(
      FPDFPageObj_NewTextObj(document, "Arial", 12.0f));
  ASSERT_TRUE(text_object);
  ScopedFPDFWideString text = GetFPDFWideString(L"Test");
  ASSERT_TRUE(FPDFText_SetText(text_object.get(), text.get()));
  ASSERT_TRUE(FPDFPage_InsertObject(page.get(), text_object.release()));
  ASSERT_TRUE(FPDFPage_GenerateContent(page.get()));
}

}  // namespace

class FPDFSaveEmbedderTest : public EmbedderTest {
 protected:
  // Imports the page of hello_world.pdf as the first page of document(), then
  // removes "Hello, world!" from it, which leaves unreferenced objects.
  void ImportAndEditHelloWorldPage() {
    ScopedFPDFDocument src_doc(FPDF_LoadDocument(
        PathService::GetTestFilePath("hello_world.pdf").c_str(), nullptr));
    ASSERT_TRUE(src_doc);
    ASSERT_TRUE(FPDF_ImportPages(document(), src_doc.get(), "1", 0));

    ScopedPage page = LoadScopedPage(0);
    ASSERT_TRUE(page);
    ASSERT_EQ(2, FPDFPage_CountObjects(page.get()));
    {
      ScopedFPDFPageObject object(FPDFPage_GetObject(page.get(), 0));
      ASSERT_TRUE(object);
      ASSERT_TRUE(FPDFPage_RemoveObject(page.get(), object.get()));
    }
    ASSERT_TRUE(FPDFPage_GenerateContent(page.get()));
  }

  std::string GetIncrementalUpdate(const std::string& filename) {
    const std::vector<uint8_t> original =
        GetFileContents(PathService::GetTestFilePath(filename).c_str());
    const std::string original_string(original.begin(), original.end());
    if (original_string.empty() || !GetString().starts_with(original_string)) {
      ADD_FAILURE() << "The saved file does not start with " << filename;
      return std::string();
    }
    return GetString().substr(original_string.size());
  }
};

TEST_F(FPDFSaveEmbedderTest, SaveSimpleDoc) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  EXPECT_THAT(GetString(), StartsWith("%PDF-1.7\r\n"));
  EXPECT_EQ(805u, GetString().size());
}

TEST_F(FPDFSaveEmbedderTest, SaveSimpleDocWithVersion) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  EXPECT_TRUE(FPDF_SaveWithVersion(document(), this, 0, 14));
  EXPECT_THAT(GetString(), StartsWith("%PDF-1.4\r\n"));
  EXPECT_EQ(805u, GetString().size());
}

TEST_F(FPDFSaveEmbedderTest, SaveSimpleDocWithBadVersion) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  EXPECT_TRUE(FPDF_SaveWithVersion(document(), this, 0, -1));
  EXPECT_THAT(GetString(), StartsWith("%PDF-1.7\r\n"));

  ClearString();
  EXPECT_TRUE(FPDF_SaveWithVersion(document(), this, 0, 0));
  EXPECT_THAT(GetString(), StartsWith("%PDF-1.7\r\n"));

  ClearString();
  EXPECT_TRUE(FPDF_SaveWithVersion(document(), this, 0, 18));
  EXPECT_THAT(GetString(), StartsWith("%PDF-1.7\r\n"));
}

TEST_F(FPDFSaveEmbedderTest, SaveSimpleDocIncremental) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  EXPECT_TRUE(FPDF_SaveWithVersion(document(), this, FPDF_INCREMENTAL, 14));
  // Version gets taken as-is from input document.
  EXPECT_THAT(GetString(), StartsWith("%PDF-1.7\n%\xa0\xf2\xa4\xf4"));

  const std::string update = GetIncrementalUpdate("hello_world.pdf");
  // TODO(crbug.com/571984145): Should start with "xref\r\n0 0\r\ntrailer\r\n"
  // and write no objects. Unmodified loaded objects 1 and 2 are written.
  EXPECT_THAT(update, StartsWith("1 0 obj\r\n"));
  EXPECT_THAT(GetDefinedObjectNumbers(update), ElementsAre(1u, 2u));
  VerifySavedDocumentWithDisplayList("hello_world");
}

TEST_F(FPDFSaveEmbedderTest, SaveSimpleDocNoIncremental) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  EXPECT_TRUE(FPDF_SaveWithVersion(document(), this, FPDF_NO_INCREMENTAL, 14));
  EXPECT_THAT(GetString(), StartsWith("%PDF-1.4\r\n"));
  EXPECT_EQ(805u, GetString().size());
}

TEST_F(FPDFSaveEmbedderTest, SaveSimpleDocRemoveSecurityDeprecated) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  EXPECT_TRUE(FPDF_SaveWithVersion(document(), this,
                                   FPDF_REMOVE_SECURITY_DEPRECATED, 14));
  EXPECT_THAT(GetString(), StartsWith("%PDF-1.4\r\n"));
  EXPECT_EQ(805u, GetString().size());
}

TEST_F(FPDFSaveEmbedderTest, SaveSimpleDocRemoveSecurity) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  EXPECT_TRUE(FPDF_SaveWithVersion(document(), this, FPDF_REMOVE_SECURITY, 14));
  EXPECT_THAT(GetString(), StartsWith("%PDF-1.4\r\n"));
  EXPECT_EQ(805u, GetString().size());
}

TEST_F(FPDFSaveEmbedderTest, SaveSimpleDocBadFlags) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  EXPECT_TRUE(FPDF_SaveWithVersion(document(), this, 999999, 14));
  EXPECT_THAT(GetString(), StartsWith("%PDF-1.4\r\n"));
  EXPECT_EQ(805u, GetString().size());
}

TEST_F(FPDFSaveEmbedderTest, SaveCopiedDoc) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));

  ScopedPage page = LoadScopedPage(0);
  EXPECT_TRUE(page);

  ScopedFPDFDocument output_doc(FPDF_CreateNewDocument());
  EXPECT_TRUE(output_doc);
  EXPECT_TRUE(FPDF_ImportPages(output_doc.get(), document(), "1", 0));
  EXPECT_TRUE(FPDF_SaveAsCopy(output_doc.get(), this, 0));
}

TEST_F(FPDFSaveEmbedderTest, SaveFilteredMetadata) {
  ASSERT_TRUE(OpenDocument("metadata_filtered.pdf"));
  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_NO_INCREMENTAL));

  // XMP metadata whose filters can be undone is written decoded, without
  // /Filter and /DecodeParms.
  EXPECT_THAT(GetString(),
              HasSubstr("<</Length 152/Subtype/XML/Type/Metadata>>stream\r\n"
                        "<?xpacket begin="));
  EXPECT_THAT(GetString(), HasSubstr("<dc:title>Compressed XMP</dc:title>"));

  // XMP metadata whose filters cannot all be undone is written as is.
  // An image filter:
  EXPECT_THAT(
      GetString(),
      HasSubstr("<</Filter/DCTDecode/Length 19/Subtype/XML/Type/Metadata>>"
                "stream\r\nnot really DCT data\r\nendstream"));
  // A filter that fails to decode the data:
  EXPECT_THAT(
      GetString(),
      HasSubstr("<</Filter/FlateDecode/Length 21/Subtype/XML/Type/Metadata>>"
                "stream\r\nnot really Flate data\r\nendstream"));
  // A filter pipeline that ends in an image filter:
  EXPECT_THAT(GetString(),
              HasSubstr("<</Filter[/ASCIIHexDecode/DCTDecode]/Length 38"
                        "/Subtype/XML/Type/Metadata>>stream\r\n"
                        "6e6f74207265616c6c79204443542064617461\r\nendstream"));
}

TEST_F(FPDFSaveEmbedderTest, SaveEditedImportedPage) {
  CreateEmptyDocument();
  ASSERT_NO_FATAL_FAILURE(ImportAndEditHelloWorldPage());

  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  ScopedSavedDoc saved_document = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_document);
  VerifyNoUnreferencedObjects(saved_document.get());

  // Only the trailer references the Info dictionary.
  EXPECT_THAT(GetString(), HasSubstr("/Creator(PDFium)"));

  ScopedSavedPage saved_page = LoadScopedSavedPage(0);
  ASSERT_TRUE(saved_page);
  EXPECT_EQ(1, FPDFPage_CountObjects(saved_page.get()));
}

TEST_F(FPDFSaveEmbedderTest, SaveLoadedDocAfterDeletingNewPage) {
  ASSERT_TRUE(OpenDocument("rectangles.pdf"));
  ASSERT_NO_FATAL_FAILURE(AddPageWithText(document(), 1));

  // The objects of the new page are the last ones in the document.
  FPDFPage_Delete(document(), 1);

  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  ScopedSavedDoc saved_document = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_document);
  EXPECT_EQ(1, FPDF_GetPageCount(saved_document.get()));
  VerifyNoUnreferencedObjects(saved_document.get());
  VerifyTrailerSize(saved_document.get());
}

TEST_F(FPDFSaveEmbedderTest, SaveNewDocAfterDeletingLastPage) {
  CreateEmptyDocument();
  ASSERT_NO_FATAL_FAILURE(AddPageWithText(document(), 0));
  ASSERT_NO_FATAL_FAILURE(AddPageWithText(document(), 1));

  // The objects of the second page are the last ones in the document.
  FPDFPage_Delete(document(), 1);

  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  ScopedSavedDoc saved_document = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_document);
  EXPECT_EQ(1, FPDF_GetPageCount(saved_document.get()));
  VerifyNoUnreferencedObjects(saved_document.get());
  VerifyTrailerSize(saved_document.get());
}

TEST_F(FPDFSaveEmbedderTest, IncrementalSaveEditedImportedPage) {
  ASSERT_TRUE(OpenDocument("rectangles.pdf"));
  ASSERT_NO_FATAL_FAILURE(ImportAndEditHelloWorldPage());

  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_INCREMENTAL));
  ScopedSavedDoc saved_document = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_document);
  EXPECT_EQ(2, FPDF_GetPageCount(saved_document.get()));
  VerifyNoUnreferencedObjects(saved_document.get());

  ScopedSavedPage saved_page = LoadScopedSavedPage(0);
  ASSERT_TRUE(saved_page);
  EXPECT_EQ(1, FPDFPage_CountObjects(saved_page.get()));
}

TEST_F(FPDFSaveEmbedderTest, IncrementalSaveAfterDeletingNewPage) {
  ASSERT_TRUE(OpenDocument("rectangles.pdf"));
  ASSERT_NO_FATAL_FAILURE(AddPageWithText(document(), 1));

  // The objects of the new page are the last ones in the document.
  FPDFPage_Delete(document(), 1);

  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_INCREMENTAL));
  ScopedSavedDoc saved_document = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_document);
  EXPECT_EQ(1, FPDF_GetPageCount(saved_document.get()));
  VerifyNoUnreferencedObjects(saved_document.get());
  VerifyTrailerSize(saved_document.get());
}

TEST_F(FPDFSaveEmbedderTest, IncrementalSaveAfterDeletingOriginalPage) {
  ASSERT_TRUE(OpenDocument("hello_world_2_pages_split_streams.pdf"));
  CPDF_Document* cpdf_doc = CPDFDocumentFromFPDFDocument(document());
  ASSERT_TRUE(cpdf_doc);
  RetainPtr<const CPDF_Dictionary> page2_dict = cpdf_doc->GetPageDictionary(1);
  ASSERT_TRUE(page2_dict);
  const uint32_t deleted_page_objnum = page2_dict->GetObjNum();
  ASSERT_NE(0u, deleted_page_objnum);

  // Deleting an original page replaces its object with a CPDF_Null that is no
  // longer reachable from the trailer.
  FPDFPage_Delete(document(), 1);

  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_INCREMENTAL));
  ScopedSavedDoc saved_document = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_document);
  EXPECT_EQ(1, FPDF_GetPageCount(saved_document.get()));

  CPDF_Document* saved_doc = CPDFDocumentFromFPDFDocument(saved_document.get());
  ASSERT_TRUE(saved_doc);
  RetainPtr<const CPDF_Object> deleted_page =
      saved_doc->GetOrParseIndirectObject(deleted_page_objnum);
  ASSERT_TRUE(deleted_page);
  EXPECT_TRUE(deleted_page->IsNull());
  VerifyTrailerSize(saved_document.get());

  ScopedSavedPage saved_page = LoadScopedSavedPage(0);
  ASSERT_TRUE(saved_page);
  VerifySavedRenderingWithDisplayList(saved_page.get(), "hello_world");
}

TEST_F(FPDFSaveEmbedderTest, IncrementalSaveAfterDeletingNewPageXRefStream) {
  ASSERT_TRUE(OpenDocument("bug_1399.pdf"));
  CPDF_Document* cpdf_doc = CPDFDocumentFromFPDFDocument(document());
  ASSERT_TRUE(cpdf_doc);
  ASSERT_TRUE(cpdf_doc->GetParser()->IsXRefStream());
  const uint32_t first_new_objnum = cpdf_doc->GetLastObjNum() + 1;

  ASSERT_NO_FATAL_FAILURE(AddPageWithText(document(), 1));
  const uint32_t last_doc_objnum = cpdf_doc->GetLastObjNum();
  ASSERT_GE(last_doc_objnum, first_new_objnum);

  // The objects of the new page are the last ones in the document.
  FPDFPage_Delete(document(), 1);

  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_INCREMENTAL));
  ScopedSavedDoc saved_document = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_document);
  EXPECT_EQ(1, FPDF_GetPageCount(saved_document.get()));

  CPDF_Document* saved_doc = CPDFDocumentFromFPDFDocument(saved_document.get());
  ASSERT_TRUE(saved_doc);
  EXPECT_TRUE(saved_doc->GetParser()->IsXRefStream());
  for (uint32_t objnum = first_new_objnum; objnum <= last_doc_objnum;
       ++objnum) {
    EXPECT_FALSE(saved_doc->GetOrParseIndirectObject(objnum));
  }

  // The incremental cross-reference stream is numbered `last_doc_objnum + 1`,
  // so /Size must stay `last_doc_objnum + 2`.
  const CPDF_Dictionary* trailer = saved_doc->GetParser()->GetTrailer();
  ASSERT_TRUE(trailer);
  EXPECT_EQ(last_doc_objnum + 2,
            static_cast<uint32_t>(trailer->GetIntegerFor("Size")));

  ScopedSavedPage saved_page = LoadScopedSavedPage(0);
  EXPECT_TRUE(saved_page);
}

TEST_F(FPDFSaveEmbedderTest, IncrementalSaveAfterRenderingWritesNoObjects) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  {
    ScopedPage page = LoadScopedPage(0);
    ASSERT_TRUE(page);
    ScopedFPDFBitmap bitmap = RenderLoadedPage(page.get());
    ASSERT_TRUE(bitmap);
  }

  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_INCREMENTAL));
  // TODO(crbug.com/571984145): Should be empty. All loaded objects from the
  // file are written even though none were modified.
  EXPECT_THAT(GetDefinedObjectNumbers(GetIncrementalUpdate("hello_world.pdf")),
              ElementsAre(1u, 2u, 3u, 4u, 5u, 6u));
  VerifySavedDocumentWithDisplayList("hello_world");
}

TEST_F(FPDFSaveEmbedderTest, IncrementalSaveWithoutChangesXRefStream) {
  ASSERT_TRUE(OpenDocument("bug_1399.pdf"));
  {
    ScopedPage page = LoadScopedPage(0);
    ASSERT_TRUE(page);
    ScopedFPDFBitmap bitmap = RenderLoadedPage(page.get());
    ASSERT_TRUE(bitmap);
  }

  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_INCREMENTAL));
  // TODO(crbug.com/571984145): Should be empty. All loaded objects from the
  // file are written even though none were modified.
  EXPECT_THAT(GetDefinedObjectNumbers(GetIncrementalUpdate("bug_1399.pdf")),
              ElementsAre(1u, 2u, 4u, 5u, 12u, 13u));

  ScopedSavedDoc saved_document = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_document);
  EXPECT_EQ(1, FPDF_GetPageCount(saved_document.get()));
  ScopedSavedPage saved_page = LoadScopedSavedPage(0);
  EXPECT_TRUE(saved_page);
}

TEST_F(FPDFSaveEmbedderTest, IncrementalSaveWritesOnlyChangedObjects) {
  ASSERT_TRUE(OpenDocument("rectangles.pdf"));
  const uint32_t first_new_objnum =
      CPDFDocumentFromFPDFDocument(document())->GetLastObjNum() + 1;
  {
    ScopedPage page = LoadScopedPage(0);
    ASSERT_TRUE(page);
    FPDF_PAGEOBJECT object = FPDFPage_GetObject(page.get(), 0);
    ASSERT_TRUE(object);
    FPDFPageObj_Transform(object, 1, 0, 0, 1, 10, 10);
    ASSERT_TRUE(FPDFPage_GenerateContent(page.get()));
  }

  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_INCREMENTAL));

  // Object 3 is the page dictionary.
  const std::vector<uint32_t> written_objects =
      GetDefinedObjectNumbers(GetIncrementalUpdate("rectangles.pdf"));
  EXPECT_THAT(written_objects, Contains(3u));
  // TODO(crbug.com/571984145): Should only contain object 3 and new objects
  // (>= `first_new_objnum`). Unmodified loaded objects 1, 2, and 4 are also
  // written.
  EXPECT_THAT(written_objects, IsSupersetOf({1u, 2u, 4u}));
  EXPECT_THAT(written_objects, Contains(Ge(first_new_objnum)));

  ScopedSavedDoc saved_document = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_document);
  EXPECT_EQ(1, FPDF_GetPageCount(saved_document.get()));
  VerifyNoUnreferencedObjects(saved_document.get(), first_new_objnum);
  VerifyTrailerSize(saved_document.get());
}

TEST_F(FPDFSaveEmbedderTest, IncrementalSaveRebuiltXRefWithObjectStream) {
  ASSERT_TRUE(OpenDocument("embedded_images.pdf"));
  int child_count = 0;
  {
    ScopedPage page = LoadScopedPage(0);
    ASSERT_TRUE(page);
    ScopedFPDFStructTree tree(FPDF_StructTree_GetForPage(page.get()));
    ASSERT_TRUE(tree);
    child_count = FPDF_StructTree_CountChildren(tree.get());
    ASSERT_GT(child_count, 0);
  }

  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_INCREMENTAL));

  ScopedSavedDoc saved_document = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_document);
  ScopedSavedPage saved_page = LoadScopedSavedPage(0);
  ASSERT_TRUE(saved_page);
  ScopedFPDFStructTree saved_tree(FPDF_StructTree_GetForPage(saved_page.get()));
  ASSERT_TRUE(saved_tree);
  EXPECT_EQ(child_count, FPDF_StructTree_CountChildren(saved_tree.get()));
}

TEST_F(FPDFSaveEmbedderTest, IncrementalSaveWithGenerationNumbers) {
  static constexpr char kFilename[] = "pixel/generation_numbers2.pdf";
  ASSERT_TRUE(OpenDocument(kFilename));
  {
    ScopedPage page = LoadScopedPage(0);
    ASSERT_TRUE(page);
  }

  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_INCREMENTAL));
  EXPECT_THAT(GetDefinedObjectNumbers(GetIncrementalUpdate(kFilename)),
              IsSupersetOf({1u, 2u, 3u}));
}

TEST_F(FPDFSaveEmbedderTest, Bug42271133) {
  ASSERT_TRUE(OpenDocument("bug_42271133.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);

  // Arbitrarily remove the first page object.
  {
    ScopedFPDFPageObject text_object(FPDFPage_GetObject(page.get(), 0));
    ASSERT_TRUE(text_object);
    ASSERT_TRUE(FPDFPage_RemoveObject(page.get(), text_object.get()));
  }

  // Regenerate dirty stream and save the document.
  ASSERT_TRUE(FPDFPage_GenerateContent(page.get()));
  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, 0));

  // Reload saved document.
  ScopedSavedDoc saved_document = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_document);
  ScopedSavedPage saved_page = LoadScopedSavedPage(0);
  ASSERT_TRUE(saved_page);

  // Assert path fill color is not changed to black.
  auto path_obj = FPDFPage_GetObject(saved_page.get(), 0);
  ASSERT_TRUE(path_obj);
  unsigned int r;
  unsigned int g;
  unsigned int b;
  unsigned int a;
  ASSERT_TRUE(FPDFPageObj_GetFillColor(path_obj, &r, &g, &b, &a));
  EXPECT_EQ(180u, r);
  EXPECT_EQ(180u, g);
  EXPECT_EQ(180u, b);
}

// Regression test for crbug.com/502030568.
TEST_F(FPDFSaveEmbedderTest, SaveFormWithLargeMatrix) {
  ASSERT_TRUE(OpenDocument("form_large_matrix.pdf"));
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));

  static constexpr char kExpectedMatrix[] =
      "/Matrix[ 9223372000000000000 0 0 9223372000000000000 0 0]";
  EXPECT_THAT(GetString(), Not(HasSubstr("/Matrix[ 0 0 0 0 0 0]")));
  EXPECT_THAT(GetString(), HasSubstr(kExpectedMatrix));

  // Verify saving the reloaded document stays stable.
  ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_doc);
  ClearString();
  EXPECT_TRUE(FPDF_SaveAsCopy(saved_doc.get(), this, 0));
  EXPECT_THAT(GetString(), HasSubstr(kExpectedMatrix));
}

TEST_F(FPDFSaveEmbedderTest, SaveLinearizedDoc) {
  const int kPageCount = 3;
  std::array<ScopedFPDFBitmap, kPageCount> original_bitmaps;

  ASSERT_TRUE(OpenDocument("linearized.pdf"));
  for (int i = 0; i < kPageCount; ++i) {
    ScopedPage page = LoadScopedPage(i);
    ASSERT_TRUE(page);
    ScopedFPDFBitmap bitmap = RenderLoadedPage(page.get());
    EXPECT_EQ(612, FPDFBitmap_GetWidth(bitmap.get()));
    EXPECT_EQ(792, FPDFBitmap_GetHeight(bitmap.get()));
    original_bitmaps[i] = std::move(bitmap);
  }

  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  EXPECT_THAT(GetString(), StartsWith("%PDF-1.6\r\n"));
  EXPECT_THAT(GetString(), HasSubstr("/Root "));
  EXPECT_THAT(GetString(), HasSubstr("/Info "));
  EXPECT_THAT(GetString(), HasSubstr("/Size 37"));
  EXPECT_THAT(GetString(), HasSubstr("35 0 obj"));
  EXPECT_THAT(GetString(), HasSubstr("36 0 obj"));
  EXPECT_THAT(GetString(), Not(HasSubstr("37 0 obj")));
  EXPECT_THAT(GetString(), Not(HasSubstr("38 0 obj")));
  EXPECT_EQ(7884u, GetString().size());

  // Make sure new document renders the same as the old one.
  ScopedSavedDoc saved_document = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_document);
  for (int i = 0; i < kPageCount; ++i) {
    ScopedSavedPage page = LoadScopedSavedPage(i);
    ASSERT_TRUE(page);
    ScopedFPDFBitmap bitmap = RenderSavedPage(page.get());
    EXPECT_TRUE(BitmapsEqual(original_bitmaps[i].get(), bitmap.get()));
  }
}

TEST_F(FPDFSaveEmbedderTest, Bug1409) {
  ASSERT_TRUE(OpenDocument("jpx_lzw.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  while (FPDFPage_CountObjects(page.get()) > 0) {
    ScopedFPDFPageObject object(FPDFPage_GetObject(page.get(), 0));
    ASSERT_TRUE(object);
    ASSERT_TRUE(FPDFPage_RemoveObject(page.get(), object.get()));
  }
  ASSERT_TRUE(FPDFPage_GenerateContent(page.get()));

  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, 0));

  // The new document should render as empty.
  ScopedSavedDoc saved_document = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_document);
  ScopedSavedPage saved_page = LoadScopedSavedPage(0);
  ASSERT_TRUE(saved_page);
  CompareDisplayList(RenderSavedPageToDisplayList(saved_page.get()),
                     "blank_page_612x792");

  EXPECT_THAT(GetString(), StartsWith("%PDF-1.7\r\n"));
  EXPECT_THAT(GetString(), HasSubstr("/Root "));
  EXPECT_THAT(GetString(), Not(HasSubstr("/Image")));
  EXPECT_LT(GetString().size(), 600u);
}

#ifdef PDF_ENABLE_XFA
TEST_F(FPDFSaveEmbedderTest, SaveXFADoc) {
  ASSERT_TRUE(OpenDocument("simple_xfa.pdf"));
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  EXPECT_THAT(GetString(), StartsWith("%PDF-1.7\r\n"));
  ScopedSavedDoc saved_document = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_document);
  // TODO(tsepez): check for XFA forms in document
}
#endif  // PDF_ENABLE_XFA

TEST_F(FPDFSaveEmbedderTest, Bug342) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  EXPECT_THAT(GetString(), HasSubstr("0000000000 65535 f\r\n"));
  EXPECT_THAT(GetString(), Not(HasSubstr("0000000000 65536 f\r\n")));
}

TEST_F(FPDFSaveEmbedderTest, Bug905142) {
  ASSERT_TRUE(OpenDocument("bug_905142.pdf"));
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  EXPECT_THAT(GetString(), HasSubstr("/Length 0"));
}

// Should not trigger a DCHECK() failure in CFX_FileBufferArchive.
// Fails because the PDF is malformed.
TEST_F(FPDFSaveEmbedderTest, Bug1328389) {
  ASSERT_TRUE(OpenDocument("bug_1328389.pdf"));
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  EXPECT_THAT(GetString(), HasSubstr("/Foo/"));
}

TEST_F(FPDFSaveEmbedderTest, IncrementalSaveWithModifications) {
  ASSERT_TRUE(OpenDocument("rectangles.pdf"));

  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);

  // Get the original bitmap for comparison
  ScopedFPDFBitmap original_bitmap = RenderLoadedPage(page.get());

  // Count text objects on a page
  auto count_text_objects = [](FPDF_PAGE page) {
    int object_count = FPDFPage_CountObjects(page);
    int text_count = 0;
    for (int i = 0; i < object_count; ++i) {
      FPDF_PAGEOBJECT obj = FPDFPage_GetObject(page, i);
      if (FPDFPageObj_GetType(obj) == FPDF_PAGEOBJ_TEXT) {
        ++text_count;
      }
    }
    return text_count;
  };

  // Verify the original PDF does not have any text objects
  EXPECT_EQ(0, count_text_objects(page.get()));

  // Add a new text object to modify the page.
  ScopedFPDFPageObject text_object(
      FPDFPageObj_NewTextObj(document(), "Arial", 12.0f));
  ScopedFPDFWideString text = GetFPDFWideString(L"Test Incremental Save");
  FPDFText_SetText(text_object.get(), text.get());
  FPDFPageObj_Transform(text_object.get(), 1, 0, 0, 1, 100, 100);
  FPDFPage_InsertObject(page.get(), text_object.release());
  ASSERT_TRUE(FPDFPage_GenerateContent(page.get()));

  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_INCREMENTAL));

  // Verify the saved document
  // Count occurrences of key markers
  auto count_occurrences = [](const std::string& str,
                              const std::string& substr) {
    size_t count = 0;
    size_t pos = 0;
    while ((pos = str.find(substr, pos)) != std::string::npos) {
      ++count;
      pos += substr.size();
    }
    return count;
  };

  // Should contain incremental save markers (original + incremental)
  std::string saved_content = GetString();
  EXPECT_EQ(2u, count_occurrences(saved_content, "trailer"));
  // In incremental PDF saving, /Prev points to the previous xref table's
  // offset. Since we're doing only one incremental save operation, there's only
  // one /Prev entry pointing to the original PDF's xref table.
  EXPECT_EQ(1u, count_occurrences(saved_content, "/Prev"));
  EXPECT_EQ(2u, count_occurrences(saved_content, "startxref"));
  EXPECT_EQ(2u, count_occurrences(saved_content, "%%EOF"));

  // Load the saved document and verify the modification is visible
  ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_doc);
  ScopedSavedPage saved_page = LoadScopedSavedPage(0);
  ASSERT_TRUE(saved_page);

  // The rendered output should be different from the original
  ScopedFPDFBitmap saved_bitmap = RenderSavedPage(saved_page.get());
  EXPECT_FALSE(BitmapsEqual(original_bitmap.get(), saved_bitmap.get()));

  // Verify the text object exists after the save
  EXPECT_EQ(1, count_text_objects(saved_page.get()));
}

TEST_F(FPDFSaveEmbedderTest, Pdf2FileVersion) {
  ASSERT_TRUE(OpenDocument("pdf20_minimal.pdf"));
  int version = 0;
  ASSERT_TRUE(FPDF_GetFileVersion(document(), &version));
  ASSERT_EQ(version, 20);

  ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_NO_INCREMENTAL));

  EXPECT_THAT(GetString(), StartsWith("%PDF-2.0\r\n"));
}

class FPDFSaveWithFontSubsetEmbedderTest : public FPDFSaveEmbedderTest {
 public:
  static constexpr std::array<FPDF_WCHAR, 38> kExpectedSingleTextAdded = {
      // "Hello, world!\r\n"
      'H', 'e', 'l', 'l', 'o', ',', ' ', 'w', 'o', 'r', 'l', 'd', '!', '\r',
      '\n',
      // "Goodbye, world!\r\n"
      'G', 'o', 'o', 'd', 'b', 'y', 'e', ',', ' ', 'w', 'o', 'r', 'l', 'd', '!',
      '\r', '\n',
      // "这是第一句。", where U+F906 is a compatibility ideograph for U+53E5.
      // TODO(crbug.com/554790604): The CMap generated for the subset font maps
      // the last two charcodes twice, so which unicode text extraction returns
      // is decided by the tie-break rather than by the font. U+4E00 is the
      // better answer of the two for the fourth character, U+53E5 for the
      // fifth; no single tie-break rule produces both.
      0x8FD9, 0x662F, 0x7B2C, 0x4E00, 0xF906, 0x3002};
  static constexpr std::array<FPDF_WCHAR, 14> kExpectedSecondTextAdded = {
      // "Hello again.", where the space is U+00A0 for the same reason as
      // above: this font's generated CMap also maps that charcode twice.
      '\r',   '\n', 'H', 'e', 'l', 'l', 'o',
      0x00A0, 'a',  'g', 'a', 'i', 'n', '.'};

  ScopedFPDFFont LoadTestFont(const std::string& font_path) {
    std::vector<uint8_t> font_data = GetFileContents(font_path.c_str());
    if (font_data.empty()) {
      return nullptr;
    }

    return ScopedFPDFFont(FPDFText_LoadFont(
        document(), font_data.data(), font_data.size(), FPDF_FONT_TRUETYPE,
        /*cid=*/true));
  }

  void InsertNewTextObject(const FPDF_PAGE& page,
                           FPDF_FONT font,
                           FPDF_WIDESTRING text,
                           const CFX_PointF& point) {
    FPDF_PAGEOBJECT text_obj =
        FPDFPageObj_CreateTextObj(document(), font, 24.0f);

    ASSERT_TRUE(FPDFText_SetText(text_obj, text));

    const FS_MATRIX matrix{1.0f, 0.0f, 0.0f, 1.0f, point.x, point.y};
    ASSERT_TRUE(FPDFPageObj_TransformF(text_obj, &matrix));
    FPDFPage_InsertObject(page, text_obj);
    ASSERT_TRUE(FPDFPage_GenerateContent(page));
  }

  // `expected` must not include the NUL terminator.
  void TestExtractedFont(pdfium::span<const FPDF_WCHAR> expected) {
    ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
    ASSERT_TRUE(saved_doc);
    ScopedSavedPage saved_page = LoadScopedSavedPage(0);
    ASSERT_TRUE(saved_page);
    ScopedFPDFTextPage text_page(FPDFText_LoadPage(saved_page.get()));
    ASSERT_TRUE(text_page);

    size_t expected_size = expected.size();
    int actual_count = FPDFText_CountChars(text_page.get());
    ASSERT_EQ(static_cast<int>(expected_size), actual_count);

    // Includes the NUL terminator.
    std::vector<FPDF_WCHAR> actual_buffer(actual_count + 1);
    ASSERT_EQ(actual_count + 1,
              FPDFText_GetText(text_page.get(), 0, actual_count,
                               actual_buffer.data()));

    EXPECT_THAT(pdfium::span(actual_buffer).first(expected_size),
                ElementsAreArray(expected));
    EXPECT_EQ(0, actual_buffer.back());
  }
};

TEST_F(FPDFSaveWithFontSubsetEmbedderTest, SaveWithSubsetWithoutNewText) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_SUBSET_NEW_FONTS));
  EXPECT_THAT(GetString(), StartsWith("%PDF-1.7\r\n"));
  EXPECT_EQ(805u, GetString().size());
}

TEST_F(FPDFSaveWithFontSubsetEmbedderTest, SaveWithoutSubsetWithNewText) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);

  ScopedFPDFFont font = LoadTestFont(PathService::GetThirdPartyFilePath(
      "NotoSansCJK/NotoSansSC-Regular.subset.otf"));
  ASSERT_TRUE(font);

  ScopedFPDFWideString text = GetFPDFWideString(L"这是第一句。");
  ASSERT_NO_FATAL_FAILURE(InsertNewTextObject(
      page.get(), font.get(), text.get(), CFX_PointF(10.0f, 10.0f)));

  CompareDisplayList(RenderLoadedPageToDisplayList(page.get()),
                     "save_new_text");

  // Verify the file size increase is larger when not subsetting the new text's
  // font.
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  EXPECT_THAT(GetString(), StartsWith("%PDF-1.7\r\n"));
  EXPECT_EQ(5052u, GetString().size());

  // Verify the text is visible.
  VerifySavedDocumentWithDisplayList("save_new_text");

  TestExtractedFont(kExpectedSingleTextAdded);
}

TEST_F(FPDFSaveWithFontSubsetEmbedderTest, SaveWithSubsetWithNewText) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);

  ScopedFPDFFont font = LoadTestFont(PathService::GetThirdPartyFilePath(
      "NotoSansCJK/NotoSansSC-Regular.subset.otf"));
  ASSERT_TRUE(font);

  ScopedFPDFWideString text = GetFPDFWideString(L"这是第一句。");
  ASSERT_NO_FATAL_FAILURE(InsertNewTextObject(
      page.get(), font.get(), text.get(), CFX_PointF(10.0f, 10.0f)));

  CompareDisplayList(RenderLoadedPageToDisplayList(page.get()),
                     "save_new_text");

  // Verify the file size increase is smaller when subsetting the new text's
  // font, since text only contains a subset of the characters in the test font.
  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_SUBSET_NEW_FONTS));
  EXPECT_THAT(GetString(), StartsWith("%PDF-1.7\r\n"));
  EXPECT_EQ(4502u, GetString().size());

  // Verify the text is visible.
  VerifySavedDocumentWithDisplayList("save_new_text");

  TestExtractedFont(kExpectedSingleTextAdded);
}

TEST_F(FPDFSaveWithFontSubsetEmbedderTest,
       SaveWithSubsetMultipleFontsMultipleTexts) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);

  ScopedFPDFFont font1 = LoadTestFont(PathService::GetThirdPartyFilePath(
      "NotoSansCJK/NotoSansSC-Regular.subset.otf"));
  ASSERT_TRUE(font1);

  ScopedFPDFWideString text1 = GetFPDFWideString(L"这是第一句。");
  ASSERT_NO_FATAL_FAILURE(InsertNewTextObject(
      page.get(), font1.get(), text1.get(), CFX_PointF(10.0f, 10.0f)));

  ScopedFPDFFont font2 = LoadTestFont(PathService::GetThirdPartyFilePath(
      "test_fonts/test_fonts/Arimo-Regular.ttf"));
  ASSERT_TRUE(font2);

  ScopedFPDFWideString text2 = GetFPDFWideString(L"Hello again.");
  ASSERT_NO_FATAL_FAILURE(InsertNewTextObject(
      page.get(), font2.get(), text2.get(), CFX_PointF(10.0f, 150.0f)));

  CompareDisplayList(RenderLoadedPageToDisplayList(page.get()),
                     "save_multiple_fonts");

  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_SUBSET_NEW_FONTS));
  EXPECT_THAT(GetString(), StartsWith("%PDF-1.7\r\n"));
  // Subsetting reduces the file from ~259KB to ~12KB. Allow a tolerance of
  // +/- 500 bytes to accommodate any potential internal changes.
  EXPECT_NEAR(GetString().size(), 12000u, 500u);

  // Verify the text is visible.
  VerifySavedDocumentWithDisplayList("save_multiple_fonts");

  std::vector<FPDF_WCHAR> expected_multiple_text_added;
  expected_multiple_text_added.reserve(kExpectedSingleTextAdded.size() +
                                       kExpectedSecondTextAdded.size());
  std::ranges::copy(kExpectedSingleTextAdded,
                    std::back_inserter(expected_multiple_text_added));
  std::ranges::copy(kExpectedSecondTextAdded,
                    std::back_inserter(expected_multiple_text_added));

  TestExtractedFont(expected_multiple_text_added);
}
