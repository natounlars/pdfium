#!/usr/bin/env python3
# Copyright 2026 The PDFium Authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
"""Converts testing/SUPPRESSIONS by combining columns 2 and 3 into one engine
column.
"""

import argparse
import os
import sys


def combine_engine_columns(v8_col, xfa_col):
  if v8_col == '*' and xfa_col == '*':
    return '*'
  if v8_col == 'nov8' and xfa_col in ('*', 'noxfa'):
    return 'nov8'
  if v8_col == '*' and xfa_col == 'noxfa':
    return 'nov8,v8'
  if v8_col == 'v8' and xfa_col == 'noxfa':
    return 'v8'
  if v8_col in ('*', 'v8') and xfa_col == 'xfa':
    return 'xfa'
  if v8_col == 'v8' and xfa_col == '*':
    return 'v8,xfa'
  raise ValueError(f'Unhandled column pair: ({v8_col}, {xfa_col})')


def convert_suppressions(input_lines):
  output_lines = []
  for line in input_lines:
    stripped = line.strip()
    if not stripped:
      output_lines.append(line)
      continue
    if stripped.startswith('#'):
      if '# There are seven space-separated columns per line' in line:
        line = line.replace('seven space-separated', 'six space-separated')
      elif '# Column 2: v8 support: *, nov8, v8' in line:
        line = '# Column 2: engine: *, nov8, v8, xfa\n'
      elif '# Column 3: xfa support: *, noxfa, xfa' in line:
        continue
      elif '# Column 4: rendering support:' in line:
        line = line.replace('Column 4:', 'Column 3:')
      elif '# Column 5: font engine:' in line:
        line = line.replace('Column 5:', 'Column 4:')
      elif '# Column 6: action,' in line:
        line = line.replace('Column 6:', 'Column 5:')
      elif '"gdi" in column 4' in line:
        line = line.replace('"gdi" in column 4', '"gdi" in column 3')
      output_lines.append(line)
      continue

    parts = stripped.split()
    if len(parts) != 7:
      raise ValueError(f'Expected 7 columns but got {len(parts)}: {line}')

    col0, col1, v8_col, xfa_col, col4, col5, col6 = parts
    engine_col = combine_engine_columns(v8_col, xfa_col)
    output_lines.append(f'{col0} {col1} {engine_col} {col4} {col5} {col6}\n')
  return output_lines


def main():
  parser = argparse.ArgumentParser(
      description='Convert SUPPRESSIONS to 6-column format.')
  parser.add_argument(
      'file',
      nargs='?',
      default=os.path.join(os.path.dirname(__file__), '..', 'SUPPRESSIONS'),
      help='Path to the SUPPRESSIONS file.')
  args = parser.parse_args()

  with open(args.file, 'r') as f:
    lines = f.readlines()

  converted = convert_suppressions(lines)

  with open(args.file, 'w') as f:
    f.writelines(converted)

  print(f'Successfully converted {args.file} to 6 columns.')


if __name__ == '__main__':
  main()
