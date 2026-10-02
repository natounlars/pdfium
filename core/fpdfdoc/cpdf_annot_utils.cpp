// Copyright 2026 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "core/fpdfdoc/cpdf_annot_utils.h"

#include "core/fpdfapi/parser/cpdf_array.h"
#include "core/fpdfapi/parser/cpdf_dictionary.h"
#include "core/fpdfapi/parser/cpdf_number.h"
#include "core/fxcrt/check.h"
#include "core/fxcrt/check_op.h"
#include "core/fxcrt/retain_ptr.h"

namespace fpdfdoc {

CPDF_Annot::Subtype StringToAnnotSubtype(const ByteString& subtype) {
  if (subtype == "Text") {
    return CPDF_Annot::Subtype::TEXT;
  }
  if (subtype == "Link") {
    return CPDF_Annot::Subtype::LINK;
  }
  if (subtype == "FreeText") {
    return CPDF_Annot::Subtype::FREETEXT;
  }
  if (subtype == "Line") {
    return CPDF_Annot::Subtype::LINE;
  }
  if (subtype == "Square") {
    return CPDF_Annot::Subtype::SQUARE;
  }
  if (subtype == "Circle") {
    return CPDF_Annot::Subtype::CIRCLE;
  }
  if (subtype == "Polygon") {
    return CPDF_Annot::Subtype::POLYGON;
  }
  if (subtype == "PolyLine") {
    return CPDF_Annot::Subtype::POLYLINE;
  }
  if (subtype == "Highlight") {
    return CPDF_Annot::Subtype::HIGHLIGHT;
  }
  if (subtype == "Underline") {
    return CPDF_Annot::Subtype::UNDERLINE;
  }
  if (subtype == "Squiggly") {
    return CPDF_Annot::Subtype::SQUIGGLY;
  }
  if (subtype == "StrikeOut") {
    return CPDF_Annot::Subtype::STRIKEOUT;
  }
  if (subtype == "Stamp") {
    return CPDF_Annot::Subtype::STAMP;
  }
  if (subtype == "Caret") {
    return CPDF_Annot::Subtype::CARET;
  }
  if (subtype == "Ink") {
    return CPDF_Annot::Subtype::INK;
  }
  if (subtype == "Popup") {
    return CPDF_Annot::Subtype::POPUP;
  }
  if (subtype == "FileAttachment") {
    return CPDF_Annot::Subtype::FILEATTACHMENT;
  }
  if (subtype == "Sound") {
    return CPDF_Annot::Subtype::SOUND;
  }
  if (subtype == "Movie") {
    return CPDF_Annot::Subtype::MOVIE;
  }
  if (subtype == "Widget") {
    return CPDF_Annot::Subtype::WIDGET;
  }
  if (subtype == "Screen") {
    return CPDF_Annot::Subtype::SCREEN;
  }
  if (subtype == "PrinterMark") {
    return CPDF_Annot::Subtype::PRINTERMARK;
  }
  if (subtype == "TrapNet") {
    return CPDF_Annot::Subtype::TRAPNET;
  }
  if (subtype == "Watermark") {
    return CPDF_Annot::Subtype::WATERMARK;
  }
  if (subtype == "3D") {
    return CPDF_Annot::Subtype::THREED;
  }
  if (subtype == "RichMedia") {
    return CPDF_Annot::Subtype::RICHMEDIA;
  }
  if (subtype == "XFAWidget") {
    return CPDF_Annot::Subtype::XFAWIDGET;
  }
  if (subtype == "Redact") {
    return CPDF_Annot::Subtype::REDACT;
  }
  return CPDF_Annot::Subtype::UNKNOWN;
}

ByteString AnnotSubtypeToString(CPDF_Annot::Subtype subtype) {
  switch (subtype) {
    case CPDF_Annot::Subtype::UNKNOWN:
      break;
    case CPDF_Annot::Subtype::TEXT:
      return "Text";
    case CPDF_Annot::Subtype::LINK:
      return "Link";
    case CPDF_Annot::Subtype::FREETEXT:
      return "FreeText";
    case CPDF_Annot::Subtype::LINE:
      return "Line";
    case CPDF_Annot::Subtype::SQUARE:
      return "Square";
    case CPDF_Annot::Subtype::CIRCLE:
      return "Circle";
    case CPDF_Annot::Subtype::POLYGON:
      return "Polygon";
    case CPDF_Annot::Subtype::POLYLINE:
      return "PolyLine";
    case CPDF_Annot::Subtype::HIGHLIGHT:
      return "Highlight";
    case CPDF_Annot::Subtype::UNDERLINE:
      return "Underline";
    case CPDF_Annot::Subtype::SQUIGGLY:
      return "Squiggly";
    case CPDF_Annot::Subtype::STRIKEOUT:
      return "StrikeOut";
    case CPDF_Annot::Subtype::STAMP:
      return "Stamp";
    case CPDF_Annot::Subtype::CARET:
      return "Caret";
    case CPDF_Annot::Subtype::INK:
      return "Ink";
    case CPDF_Annot::Subtype::POPUP:
      return "Popup";
    case CPDF_Annot::Subtype::FILEATTACHMENT:
      return "FileAttachment";
    case CPDF_Annot::Subtype::SOUND:
      return "Sound";
    case CPDF_Annot::Subtype::MOVIE:
      return "Movie";
    case CPDF_Annot::Subtype::WIDGET:
      return "Widget";
    case CPDF_Annot::Subtype::SCREEN:
      return "Screen";
    case CPDF_Annot::Subtype::PRINTERMARK:
      return "PrinterMark";
    case CPDF_Annot::Subtype::TRAPNET:
      return "TrapNet";
    case CPDF_Annot::Subtype::WATERMARK:
      return "Watermark";
    case CPDF_Annot::Subtype::THREED:
      return "3D";
    case CPDF_Annot::Subtype::RICHMEDIA:
      return "RichMedia";
    case CPDF_Annot::Subtype::XFAWIDGET:
      return "XFAWidget";
    case CPDF_Annot::Subtype::REDACT:
      return "Redact";
  }
  return ByteString();
}

CFX_FloatRect RectFromQuadPointsArray(const CPDF_Array* array, size_t index) {
  DCHECK(array);
  DCHECK_LT(index, array->size() / 8);

  // QuadPoints consists of 4 pairs of numbers
  // ([ pair0, pair1, pair2, pair3 ]), where
  // pair0 = top_left
  // pair1 = top_right
  // pair2 = bottom_left
  // pair3 = bottom_right
  //
  // On the other hand, /Rect consists of 2 pairs [pair0, pair1] where:
  // pair0 = bottom_left
  // pair1 = top_right.

  return CFX_FloatRect(
      array->GetFloatAt(4 + index * 8), array->GetFloatAt(5 + index * 8),
      array->GetFloatAt(2 + index * 8), array->GetFloatAt(3 + index * 8));
}

CFX_FloatRect BoundingRectFromQuadPoints(const CPDF_Dictionary* annot_dict) {
  CFX_FloatRect ret;
  RetainPtr<const CPDF_Array> array = annot_dict->GetArrayFor("QuadPoints");
  size_t quad_point_count = array ? QuadPointCount(array.Get()) : 0;
  if (quad_point_count == 0) {
    return ret;
  }

  ret = RectFromQuadPointsArray(array.Get(), 0);
  for (size_t i = 1; i < quad_point_count; ++i) {
    CFX_FloatRect rect = RectFromQuadPointsArray(array.Get(), i);
    ret.Union(rect);
  }
  return ret;
}

CFX_FloatRect RectFromQuadPoints(const CPDF_Dictionary* annot_dict,
                                 size_t index) {
  RetainPtr<const CPDF_Array> array = annot_dict->GetArrayFor("QuadPoints");
  size_t quad_point_count = array ? QuadPointCount(array.Get()) : 0;
  if (index >= quad_point_count) {
    return CFX_FloatRect();
  }
  return RectFromQuadPointsArray(array.Get(), index);
}

size_t QuadPointCount(const CPDF_Array* array) {
  return array->size() / 8;
}

bool IsValidBorderArray(const CPDF_Array* border) {
  if (!border || border->size() < 3) {
    return false;
  }
  for (size_t i = 0; i < 3; ++i) {
    if (!border->GetNumberAt(i)) {
      return false;
    }
  }
  if (border->size() >= 4) {
    RetainPtr<const CPDF_Array> dash = border->GetArrayAt(3);
    if (!dash) {
      return false;
    }
    for (size_t i = 0; i < dash->size(); ++i) {
      if (!dash->GetNumberAt(i)) {
        return false;
      }
    }
  }
  return true;
}

}  // namespace fpdfdoc
