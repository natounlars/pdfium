// Copyright 2017 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original code copyright 2014 Foxit Software Inc. http://www.foxitsoftware.com

#include "xfa/fxfa/parser/cxfa_timezoneprovider.h"

#include <stdlib.h>
#include <time.h>
#include <mutex>

#include "build/build_config.h"

#if BUILDFLAG(IS_WIN)
#define TIMEZONE _timezone
#define TZSET _tzset
#else
#define TZSET tzset
#define TIMEZONE timezone
#endif

namespace {

std::once_flag g_time_zone_once;

}  // namespace

CXFA_TimeZoneProvider::CXFA_TimeZoneProvider() {
  std::call_once(g_time_zone_once, [] { TZSET(); });
  tz_minutes_ = TIMEZONE / -60;
}

CXFA_TimeZoneProvider::~CXFA_TimeZoneProvider() = default;
