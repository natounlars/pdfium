// Copyright 2016 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "xfa/fxfa/parser/cxfa_measurement.h"

#include <math.h>

#include "core/fxcrt/bytestring.h"
#include "core/fxcrt/compiler_specific.h"
#include "core/fxcrt/fx_extension.h"
#include "core/fxcrt/notreached.h"

namespace {

constexpr float kPtToInch = 72;
constexpr float kPtToCm = kPtToInch / 2.54f;
constexpr float kPtToMm = kPtToCm / 10;
constexpr float kPtToMp = 0.001f;
constexpr float kPtToPc = 12;

}  // namespace

CXFA_Measurement::CXFA_Measurement(WideStringView wsMeasure) {
  SetString(wsMeasure);
}

CXFA_Measurement::CXFA_Measurement() {
  Set(-1, XFA_Unit::Unknown);
}

CXFA_Measurement::CXFA_Measurement(float fValue, XFA_Unit eUnit) {
  Set(fValue, eUnit);
}

void CXFA_Measurement::SetString(WideStringView wsMeasure) {
  if (wsMeasure.Front() == L'=') {
    wsMeasure = wsMeasure.Substr(1);
  }

  if (wsMeasure.IsEmpty()) {
    Set(0, XFA_Unit::Unknown);
    return;
  }

  size_t nUsedLen = 0;
  float fValue = FXSYS_wcstof(wsMeasure, &nUsedLen);
  if (!isfinite(fValue)) {
    fValue = 0.0f;
  }
  Set(fValue, GetUnitFromString(wsMeasure.Substr(nUsedLen)));
}

WideString CXFA_Measurement::ToString() const {
  const char* unit = "";
  switch (GetUnit()) {
    case XFA_Unit::Mm:
      unit = "mm";
      break;
    case XFA_Unit::Pt:
      unit = "pt";
      break;
    case XFA_Unit::In:
      unit = "in";
      break;
    case XFA_Unit::Cm:
      unit = "cm";
      break;
    case XFA_Unit::Mp:
      unit = "mp";
      break;
    case XFA_Unit::Pc:
      unit = "pc";
      break;
    case XFA_Unit::Em:
      unit = "em";
      break;
    case XFA_Unit::Percent:
      unit = "%";
      break;
    default:
      break;
  }
  return WideString::FromASCII(
      ByteString::Format("%.8g%s", GetValue(), unit).AsStringView());
}

float CXFA_Measurement::ToUnit(XFA_Unit eUnit) const {
  float f;
  return ToUnitInternal(eUnit, &f) ? f : 0;
}

bool CXFA_Measurement::ToUnitInternal(XFA_Unit eUnit, float* fValue) const {
  *fValue = GetValue();
  XFA_Unit eFrom = GetUnit();
  if (eFrom == eUnit) {
    return true;
  }

  switch (eFrom) {
    case XFA_Unit::Pt:
      break;
    case XFA_Unit::Mm:
      *fValue *= kPtToMm;
      break;
    case XFA_Unit::In:
      *fValue *= kPtToInch;
      break;
    case XFA_Unit::Cm:
      *fValue *= kPtToCm;
      break;
    case XFA_Unit::Mp:
      *fValue *= kPtToMp;
      break;
    case XFA_Unit::Pc:
      *fValue *= kPtToPc;
      break;
    default:
      *fValue = 0;
      return false;
  }
  switch (eUnit) {
    case XFA_Unit::Pt:
      return true;
    case XFA_Unit::Mm:
      *fValue /= kPtToMm;
      return true;
    case XFA_Unit::In:
      *fValue /= kPtToInch;
      return true;
    case XFA_Unit::Cm:
      *fValue /= kPtToCm;
      return true;
    case XFA_Unit::Mp:
      *fValue /= kPtToMp;
      return true;
    case XFA_Unit::Pc:
      *fValue /= kPtToPc;
      return true;
    default:
      NOTREACHED();
  }
}

// static
XFA_Unit CXFA_Measurement::GetUnitFromString(WideStringView wsUnit) {
  if (wsUnit.EqualsASCII("mm")) {
    return XFA_Unit::Mm;
  }
  if (wsUnit.EqualsASCII("pt")) {
    return XFA_Unit::Pt;
  }
  if (wsUnit.EqualsASCII("in")) {
    return XFA_Unit::In;
  }
  if (wsUnit.EqualsASCII("cm")) {
    return XFA_Unit::Cm;
  }
  if (wsUnit.EqualsASCII("pc")) {
    return XFA_Unit::Pc;
  }
  if (wsUnit.EqualsASCII("mp")) {
    return XFA_Unit::Mp;
  }
  if (wsUnit.EqualsASCII("em")) {
    return XFA_Unit::Em;
  }
  if (wsUnit.EqualsASCII("%")) {
    return XFA_Unit::Percent;
  }
  return XFA_Unit::Unknown;
}
