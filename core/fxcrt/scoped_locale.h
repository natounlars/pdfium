// Copyright 2024 The PDFium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CORE_FXCRT_SCOPED_LOCALE_H_
#define CORE_FXCRT_SCOPED_LOCALE_H_

#include <string>

#include "build/build_config.h"

namespace pdfium {

// Sets the given `locale` on construction, and restores the previous locale
// on destruction.
class ScopedLocale {
 public:
#if BUILDFLAG(IS_LINUX) || BUILDFLAG(IS_CHROMEOS)
  explicit ScopedLocale(const std::string& locale);
  ~ScopedLocale();
#else
  explicit ScopedLocale(const std::string& locale) {}
  ~ScopedLocale() = default;
#endif

  ScopedLocale(const ScopedLocale&) = delete;
  ScopedLocale& operator=(const ScopedLocale&) = delete;

#if BUILDFLAG(IS_LINUX) || BUILDFLAG(IS_CHROMEOS)
 private:
  std::string prev_locale_;
#endif
};

}  // namespace pdfium

#endif  // CORE_FXCRT_SCOPED_LOCALE_H_
