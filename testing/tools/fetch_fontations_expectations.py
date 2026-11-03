#!/usr/bin/env python3
# Copyright 2026 The PDFium Authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
"""Fetches fontations expected images from ResultDB for trybot runs."""

import argparse
import json
import os
import shutil
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

import common
import pngdiffer
from suppressor import Suppressor

_BOT_CONFIGS = [
    ('linux_xfa_skia_rust', 'linux', None),
    ('mac_xfa_skia_rust', 'mac', 'arm'),
    ('win_xfa_skia_rust', 'win', None),
]

_PNG_OPTIMIZER = 'optipng'


class _FakeFinder:

  def __init__(self, testing_dir, os_name):
    self._testing_dir = testing_dir
    self._os_name = os_name

  def TestingDir(self):
    return self._testing_dir

  def ExecutablePath(self, name):
    return '/bin/true'

  @property
  def os_name(self):
    return self._os_name


def _FindPixelSourceFiles(pixel_dir):
  """Builds a map from test base name to (directory, filename)."""
  source_files = {}
  for root, _, files in os.walk(pixel_dir):
    for f in files:
      if (f.endswith('.in') or f.endswith('.pdf')) and '_expected' not in f:
        base = os.path.splitext(f)[0]
        source_files[base] = (root, f)
  return source_files


def _GetBuildBucketIds(issue, patchset):
  """Discovers build IDs for the target bots using bb CLI."""
  host = 'pdfium-review.googlesource.com'
  tag = f'buildset:patch/gerrit/{host}/{issue}/{patchset}'
  cmd = ['bb', 'ls', '-t', tag, '--json']
  res = subprocess.run(cmd, capture_output=True, text=True, check=True)
  builds = {}
  for line in res.stdout.splitlines():
    if not line.strip():
      continue
    b = json.loads(line)
    builder = b.get('builder', {}).get('builder')
    bid = b.get('id')
    if builder and bid:
      builds[builder] = bid
  return builds


def _GetFailedPixelTests(build_id):
  """Queries ResultDB for failing pixel tests in the fontations suite."""
  cmd = [
      'rdb', 'query', '-json', '-u', '-test', '.*run_pixel_tests.*',
      f'build-{build_id}'
  ]
  res = subprocess.run(cmd, capture_output=True, text=True, check=True)
  failed_tests = set()
  for line in res.stdout.splitlines():
    if not line.strip():
      continue
    d = json.loads(line)
    tr = d.get('testResult')
    if not tr or tr.get('status') != 'FAIL':
      continue
    suite = tr.get('variant', {}).get('def', {}).get('test_suite', '')
    if 'fontations' not in suite:
      continue
    failed_tests.add(tr['testId'].split('run_pixel_tests/')[1])

  filtered = []
  for t in sorted(failed_tests):
    if any(other.startswith(f'{t}/') for other in failed_tests):
      continue
    if '/' in t:
      p = t.split('/')
      filtered.append((p[0], int(p[1])))
    else:
      filtered.append((t, 0))
  return filtered


def _GetActualImageArtifacts(build_id):
  """Queries ResultDB for actual_image artifact download URLs."""
  req = {
      'invocations': [f'invocations/build-{build_id}'],
      'predicate': {
          'artifactIdRegexp': 'actual_image',
          'testResultPredicate': {
              'testIdRegexp': '.*run_pixel_tests.*'
          }
      }
  }
  p = subprocess.run(
      ['rdb', 'rpc', 'luci.resultdb.v1.ResultDB', 'QueryArtifacts'],
      input=json.dumps(req),
      capture_output=True,
      text=True,
      check=True)
  arts = json.loads(p.stdout).get('artifacts', [])
  artifacts_by_test = {}
  for a in arts:
    test_part = a['name'].split('/tests/')[1].split('/results/')[0]
    test_id = urllib.parse.unquote(test_part).split('run_pixel_tests/')[1]
    parts = test_id.split('/')
    name = parts[0]
    page = int(parts[1]) if len(parts) > 1 else 0
    artifacts_by_test[(name, page)] = a['fetchUrl']
  return artifacts_by_test


def _DownloadWithRetry(url, max_retries=3):
  """Downloads content from url with retry on transient network errors."""
  for attempt in range(max_retries):
    try:
      with urllib.request.urlopen(url) as resp:
        return resp.read()
    except (urllib.error.HTTPError, urllib.error.URLError):
      if attempt == max_retries - 1:
        raise
      time.sleep(1 + attempt)


def _GetReferenceImagePath(suppressor, filename, source_dir, page):
  """Resolves the existing non-fontations expected image path."""
  templates = pngdiffer._PathTemplates(filename, source_dir, '/tmp', suppressor)
  return templates.GetExpectedPath(page)


def main():
  parser = argparse.ArgumentParser(
      description='Manage fontations expected images from ResultDB.')
  parser.add_argument('--issue', default='162910', help='Gerrit issue number')
  parser.add_argument(
      '--patchset', default='1', help='Patchset number with trybot runs')
  parser.add_argument(
      '--copy-reference',
      action='store_true',
      help='Copy official non-fontations reference images to target paths')
  parser.add_argument(
      '--fetch-actual',
      action='store_true',
      help='Fetch actual images from ResultDB and overwrite target paths')
  parser.add_argument(
      '--dry-run',
      action='store_true',
      help='Print actions without modifying files')
  args = parser.parse_args()

  if not args.copy_reference and not args.fetch_actual:
    parser.error('Must specify either --copy-reference or --fetch-actual')

  repo_root = os.path.dirname(os.path.dirname(os.path.dirname(__file__)))
  testing_dir = os.path.join(repo_root, 'testing')
  pixel_dir = os.path.join(testing_dir, 'resources', 'pixel')

  source_files = _FindPixelSourceFiles(pixel_dir)
  print(f'Found {len(source_files)} pixel test source files.')

  print(f'Discovering trybots for issue {args.issue} ps {args.patchset}...')
  build_map = _GetBuildBucketIds(args.issue, args.patchset)

  targets = []
  for bot_name, os_name, mac_platform in _BOT_CONFIGS:
    bid = build_map.get(bot_name)
    if not bid:
      print(f'WARNING: Bot {bot_name} not found in try results!')
      continue

    print(f'Processing {bot_name} (build {bid})...')
    common.os_name = lambda o=os_name: o
    common.mac_platform = lambda m=mac_platform: m
    suppr = Suppressor(
        _FakeFinder(testing_dir, os_name),
        features=['V8', 'XFA', 'SKIA'],
        js_disabled=False,
        xfa_disabled=False,
        rendering_option='skia',
        font_engine='freetype')

    failures = _GetFailedPixelTests(bid)
    print(f'  Found {len(failures)} failures.')

    artifacts = {}
    if args.fetch_actual:
      artifacts = _GetActualImageArtifacts(bid)

    for name, page in failures:
      if name not in source_files:
        print(f'  WARNING: Test {name} not found in pixel resources!')
        continue

      src_dir, src_file = source_files[name]
      ref_path = _GetReferenceImagePath(suppr, src_file, src_dir, page)
      target_filename = (
          f'{name}_expected_skia_fontations_{os_name}.pdf.{page}.png')
      target_path = os.path.join(src_dir, target_filename)

      targets.append({
          'bot': bot_name,
          'os': os_name,
          'name': name,
          'page': page,
          'ref_path': ref_path,
          'target_path': target_path,
          'fetch_url': artifacts.get((name, page)),
      })

  print(f'Total target files to process: {len(targets)}')

  if args.copy_reference:
    print('Copying official reference images to target paths...')
    for t in targets:
      ref = t['ref_path']
      target = t['target_path']
      if not os.path.exists(ref):
        print(f'WARNING: Reference image does not exist: {ref}')
        continue
      print(f'Copy: {os.path.basename(ref)} -> {os.path.basename(target)}')
      if not args.dry_run:
        shutil.copyfile(ref, target)

  if args.fetch_actual:
    has_optipng = bool(shutil.which(_PNG_OPTIMIZER))
    if not has_optipng:
      print(f'WARNING: {_PNG_OPTIMIZER} not found; skipping optimization.')

    print('Fetching actual fontations images from ResultDB...')
    for t in targets:
      url = t['fetch_url']
      target = t['target_path']
      if not url:
        print(f'WARNING: No artifact URL for {t["name"]} p{t["page"]}')
        continue
      print(f'Fetch: {os.path.basename(target)}')
      if not args.dry_run:
        data = _DownloadWithRetry(url)
        with open(target, 'wb') as f:
          f.write(data)
        if has_optipng:
          subprocess.run([_PNG_OPTIMIZER, '-quiet', target], check=False)


if __name__ == '__main__':
  main()
