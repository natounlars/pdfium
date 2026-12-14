#!/usr/bin/env python3
# Copyright 2026 The Chromium Authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
"""Temporary test hook applying crrev.com/c/8977412 + crrev.com/c/8979570."""

import pathlib
import shutil
import sys


def _remove_path(path: pathlib.Path) -> None:
  if path.is_dir():
    shutil.rmtree(path)
  elif path.exists():
    path.unlink()


def _replace_once(
    path: pathlib.Path,
    old: str,
    new: str,
    *,
    already_done_check,
) -> None:
  text = path.read_text(encoding='utf-8')
  if already_done_check(text):
    return
  if old not in text:
    raise RuntimeError(f'Expected snippet not found in {path}:\n{old}')
  path.write_text(text.replace(old, new, 1), encoding='utf-8')


def patch_root(root: pathlib.Path) -> None:
  # 1. Remove legacy non-unified module files (crrev.com/c/8977412).
  for rel in (
      'build/config/apple/apple_sdk.gni',
      'build/config/c++/modules.gni',
      'buildtools/third_party/libc++/modules.gni',
      'build/modules/android-arm',
      'build/modules/android-arm64',
      'build/modules/android-x64',
      'build/modules/android-x86',
      'build/modules/fuchsia',
      'build/modules/linux',
      'build/modules/linux-x64',
      'build/modules/mac_xcode2600',
      'build/modules/win',
      'build/modules/modularize',
  ):
    _remove_path(root / rel)

  # 2. Remove dead modules.gni imports.
  for rel in (
      'build/config/c++/BUILD.gn',
      'build/config/compiler/BUILD.gn',
  ):
    _replace_once(
        root / rel,
        'import("//build/config/c++/modules.gni")\n',
        '',
        already_done_check=lambda t: 'c++/modules.gni' not in t,
    )

  # 3. build/config/c++/c++.gni: remove use_unified_system_module & use_cxx23.
  cpp_gni = root / 'build/config/c++/c++.gni'
  _replace_once(
      cpp_gni,
      '\n'
      '  # Unified modules controls whether we unify sysroot, libc++, and'
      ' builtins\n'
      '  # into a single module.\n'
      '  use_unified_system_module = true\n'
      '}\n'
      '\n'
      'if (enable_strict_deps) {\n'
      '  assert(use_unified_system_module, "strict deps requires unified'
      ' modules")\n'
      '}\n',
      '}\n',
      already_done_check=lambda t: 'use_unified_system_module' not in t,
  )
  _replace_once(
      cpp_gni,
      '      # Due to libc++ headers having different dependencies in'
      ' different\n'
      '      # language modes, see crbug.com/507307601\n'
      '      use_cxx23 ' + chr(38) * 2 + '\n',
      '',
      already_done_check=lambda t: ('use_cxx23 ' + chr(38) * 2) not in t,
  )

  # 4. build/modules/BUILD.gn: unwrap use_unified_system_module.
  modules_gn = root / 'build/modules/BUILD.gn'
  _replace_once(
      modules_gn,
      'import("//build/config/c++/c++.gni")\n',
      '',
      already_done_check=lambda t: 'config/c++/c++.gni' not in t,
  )
  _replace_once(
      modules_gn,
      'import("//buildtools/third_party/libc++/modules.gni")\n',
      '',
      already_done_check=lambda t: 'libc++/modules.gni' not in t,
  )
  _replace_once(
      modules_gn,
      'group("modules") {\n'
      '  deps = [ "//build/modules/modularize:no_modules" ]\n'
      '}\n\n',
      '',
      already_done_check=lambda t: 'group("modules")' not in t,
  )
  text = modules_gn.read_text(encoding='utf-8')
  if 'if (use_unified_system_module)' in text:
    start_marker = 'if (use_unified_system_module) {\n'
    if start_marker not in text or not text.rstrip().endswith('}'):
      raise RuntimeError(f'Unexpected format in {modules_gn}')
    text = text.replace(start_marker, '', 1)
    idx = text.rfind('}')
    text = text[:idx] + text[idx + 1 :]
    text = text.replace(
        '"Unsupported unified modules os: ${target_os}"',
        '"Unsupported Clang modules os: ${target_os}"',
        1,
    )
    modules_gn.write_text(text, encoding='utf-8')

  # 5. build/modules/unified/modulemap_config.py: add lazy crtdbg.h on Win.
  _replace_once(
      root / 'build/modules/unified/modulemap_config.py',
      "        Header('ctype.h'),\n",
      "        Header('crtdbg.h', exists=is_win, lazy=True),\n"
      "        Header('ctype.h'),\n",
      already_done_check=lambda t: "'crtdbg.h'" in t,
  )

  # 6. buildtools/third_party/libc++/BUILD.gn: drop legacy non-unified targets.
  libcxx_gn = root / 'buildtools/third_party/libc++/BUILD.gn'
  _replace_once(
      libcxx_gn,
      'import("//buildtools/third_party/libc++/modules.gni")\n'
      '\n'
      'if (is_mac) {\n'
      '  import("//build/config/mac/mac_sdk.gni")\n'
      '}\n',
      '',
      already_done_check=lambda t: 'libc++/modules.gni' not in t,
  )
  text = libcxx_gn.read_text(encoding='utf-8')
  if 'use_unified_system_module' in text:
    start_marker = 'config("builtin_modulemap") {\n'
    end_marker = (
        '} else {\n'
        '  # This is a no-op target for when use_clang_modules = false.'
    )
    start = text.find(start_marker)
    end = text.find(end_marker)
    if start < 0 or end < 0 or end <= start:
      raise RuntimeError(f'Unexpected format in {libcxx_gn}')
    replacement = (
        '# We have a single module for the whole sysroot + libc++ + builtins.\n'
        'if (use_clang_modules) {\n'
        '  group("all_modules") {\n'
        '    public_deps = [ "//build/modules:system" ]\n'
        '  }\n'
    )
    libcxx_gn.write_text(text[:start] + replacement + text[end:], encoding='utf-8')

  print('PATCHED_UNIFIED_AND_CXX20_MODULES:', root)


if __name__ == '__main__':
  patch_root(pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else '.'))
