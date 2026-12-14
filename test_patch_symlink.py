#!/usr/bin/env python3
# Copyright 2026 The Chromium Authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
"""Temporary test hook applying crrev.com/c/8977335 to build/symlink.py."""

import pathlib
import sys


def _replace_once(path: pathlib.Path, old: str, new: str) -> None:
  text = path.read_text(encoding='utf-8')
  if new in text:
    return
  if old not in text:
    raise RuntimeError(f'Expected snippet not found in {path}:\n{old}')
  path.write_text(text.replace(old, new, 1), encoding='utf-8')


def patch_root(root: pathlib.Path) -> None:
  symlink_py = root / 'build' / 'symlink.py'
  _replace_once(
      symlink_py,
      '        if len(sources) == 1 and not os.path.isdir(target):\n'
      '            t = target\n'
      '        t = os.path.expanduser(t)\n'
      '        if os.path.realpath(t) == os.path.realpath(s):\n'
      '            continue\n',
      '        if len(sources) == 1 and (\n'
      '            os.path.islink(target) or not os.path.isdir(target)\n'
      '        ):\n'
      '            t = target\n'
      '        t = os.path.expanduser(t)\n'
      '        resolved_s = (\n'
      "            s if os.name == 'nt' else os.path.join(os.path.dirname(t),"
      ' s)\n'
      '        )\n'
      '        if os.path.realpath(t) == os.path.realpath(resolved_s):\n'
      '            continue\n',
  )
  _replace_once(
      symlink_py,
      '            if e.errno == errno.EEXIST and options.force:\n'
      '                if os.path.isdir(t):\n'
      '                    shutil.rmtree(t, ignore_errors=True)\n'
      '                else:\n'
      '                    os.remove(t)\n'
      '                os.symlink(s, t)\n',
      '            if e.errno == errno.EEXIST and options.force:\n'
      '                if os.path.isdir(t) and not os.path.islink(t):\n'
      '                    shutil.rmtree(t, ignore_errors=True)\n'
      '                else:\n'
      '                    os.remove(t)\n'
      '                os.symlink(s, t)\n',
  )
  _replace_once(
      symlink_py,
      '            if options.force:\n'
      '                if os.path.isdir(t):\n'
      '                    shutil.rmtree(t, ignore_errors=True)\n'
      '                else:\n'
      '                    os.remove(t)\n'
      '                subprocess.check_output(e.cmd,'
      ' stderr=subprocess.STDOUT)\n',
      '            if options.force:\n'
      '                if os.path.isdir(t) and not os.path.islink(t):\n'
      '                    shutil.rmtree(t, ignore_errors=True)\n'
      '                else:\n'
      '                    os.remove(t)\n'
      '                subprocess.check_output(e.cmd,'
      ' stderr=subprocess.STDOUT)\n',
  )
  print('PATCHED_SYMLINK_PY:', symlink_py)


if __name__ == '__main__':
  patch_root(pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else '.'))
