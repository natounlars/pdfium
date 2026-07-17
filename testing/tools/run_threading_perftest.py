#!/usr/bin/env python3
# Copyright 2026 The PDFium Authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
"""Runs the PDFium independent-document threading benchmark."""

import argparse
import json
import os
import subprocess
import sys

from common import DirectoryFinder


def ParseThreadCounts(value):
  try:
    counts = [int(item) for item in value.split(',')]
  except ValueError as exc:
    raise argparse.ArgumentTypeError(
        'thread counts must be comma-separated integers') from exc
  if not counts or any(count <= 0 for count in counts):
    raise argparse.ArgumentTypeError('thread counts must be positive')
  if len(counts) != len(set(counts)):
    raise argparse.ArgumentTypeError('thread counts must not repeat')
  return counts


def RunBenchmark(binary, args, thread_count):
  command = [
      binary,
      '--scenario=%s' % args.scenario,
      '--workload=%s' % args.workload,
      '--malloc-thread-cache=%s' % args.malloc_thread_cache,
      '--threads=%d' % thread_count,
      '--iterations=%d' % args.iterations,
      '--warmup=%d' % args.warmup,
      '--trials=%d' % args.trials,
      '--page=%d' % args.page,
      args.pdf_path,
  ]
  completed = subprocess.run(
      command, capture_output=True, check=False, encoding='utf-8')
  if completed.returncode:
    if completed.stderr:
      sys.stderr.write(completed.stderr)
    raise RuntimeError('benchmark failed for %d thread(s)' % thread_count)
  try:
    result = json.loads(completed.stdout)
  except json.JSONDecodeError as exc:
    raise RuntimeError('benchmark produced invalid JSON') from exc
  if result.get('threads') != thread_count:
    raise RuntimeError('benchmark reported an unexpected thread count')
  return result


def main():
  parser = argparse.ArgumentParser(
      description='Measure PDFium independent-document thread scaling.')
  parser.add_argument('pdf_path')
  parser.add_argument('--build-dir', default=os.path.join('out', 'Release'))
  parser.add_argument(
      '--threads',
      type=ParseThreadCounts,
      default=[1, 2, 4],
      help='comma-separated worker counts (default: 1,2,4)')
  parser.add_argument(
      '--scenario',
      choices=['load_render_close', 'reuse_document'],
      default='reuse_document')
  parser.add_argument(
      '--workload',
      choices=['fill_only', 'render_only', 'fill_and_render'],
      default='fill_and_render')
  parser.add_argument(
      '--malloc-thread-cache', choices=['off', 'on'], default='off')
  parser.add_argument('--iterations', type=int, default=20)
  parser.add_argument('--warmup', type=int, default=2)
  parser.add_argument('--trials', type=int, default=5)
  parser.add_argument('--page', type=int, default=0)
  args = parser.parse_args()

  binary = DirectoryFinder(
      args.build_dir).ExecutablePath('pdfium_threading_perftest')
  if not os.path.isfile(binary) or not os.access(binary, os.X_OK):
    parser.error("benchmark executable not found at '%s'" % binary)

  try:
    runs = [RunBenchmark(binary, args, count) for count in args.threads]
  except RuntimeError as exc:
    print('error: %s' % exc, file=sys.stderr)
    return 1

  baseline = next((run for run in runs if run['threads'] == 1), None)
  oracle = baseline or runs[0]
  identity_fields = ('benchmark', 'scenario', 'workload', 'input', 'page_index',
                     'bitmap_width', 'bitmap_height', 'render_flags',
                     'bitmap_alpha', 'renderer', 'font_backend', 'debug_build',
                     'independent_document_threads', 'malloc_thread_cache',
                     'checksum')
  for run in runs:
    for field in identity_fields:
      if run.get(field) != oracle.get(field):
        print(
            'error: %s differs between thread counts' % field, file=sys.stderr)
        return 1

  baseline_throughput = (
      baseline['operations_per_second'] if baseline else None)
  for run in runs:
    if baseline_throughput:
      speedup = run['operations_per_second'] / baseline_throughput
      run['speedup_vs_one_thread'] = speedup
      run['parallel_efficiency'] = speedup / run['threads']
    else:
      run['speedup_vs_one_thread'] = None
      run['parallel_efficiency'] = None

  output = {
      'schema_version': 1,
      'benchmark': 'pdfium_independent_document_threads',
      'baseline_threads': 1 if baseline else None,
      'runs': runs,
  }
  print(json.dumps(output, indent=2, sort_keys=True))
  return 0


if __name__ == '__main__':
  sys.exit(main())
