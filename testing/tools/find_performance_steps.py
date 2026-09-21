#!/usr/bin/env python3
# Copyright 2026 The PDFium Authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
"""Finds performance step functions (regressions or improvements) in CI."""

import argparse
from collections import defaultdict
from datetime import datetime
from datetime import timedelta
from datetime import timezone
import json
import subprocess
import sys


def ParseISO8601(date_str, is_until=False):
  """Parses an ISO-8601 date or date-time string into a UTC datetime."""
  dt = datetime.fromisoformat(date_str)
  if dt.tzinfo is None:
    dt = dt.replace(tzinfo=timezone.utc)
  if is_until and len(date_str) <= 10:
    dt = dt.replace(hour=23, minute=59, second=59, microsecond=999999)
  return dt


def GetCIBuilders():
  """Returns a list of all CI builders for the pdfium project."""
  cmd = ['bb', 'builders', 'pdfium/ci']
  proc = subprocess.run(cmd, capture_output=True, text=True, check=False)
  builders = []
  for line in proc.stdout.splitlines():
    line = line.strip()
    if line.startswith('pdfium/ci/'):
      builders.append(line.replace('pdfium/ci/', ''))
  return sorted(builders)


def GetBuildsForBuilder(builder, since_dt, until_dt):
  """Fetches successful builds for `builder` within the date range."""
  cmd = ['bb', 'ls', f'pdfium/ci/{builder}', '-status', 'success', '-json']
  proc = subprocess.Popen(
      cmd, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
  builds = []
  for line in proc.stdout:
    line = line.strip()
    if not line:
      continue
    try:
      d = json.loads(line)
      ct_str = d.get('createTime') or d.get('startTime')
      if not ct_str:
        continue
      ct = datetime.fromisoformat(
          ct_str.rstrip('Z')).replace(tzinfo=timezone.utc)
      if ct > until_dt:
        continue
      if ct < since_dt:
        proc.terminate()
        break

      bid = d.get('id')
      bnum = d.get('number')
      commit = ''
      for t in d.get('tags', []):
        val = t.get('value', '')
        if t.get('key') == 'buildset' and 'commit/gitiles' in val:
          commit = val.split('/')[-1]
          break
      if bid:
        builds.append({
            'id': bid,
            'number': bnum,
            'commit': commit,
            'create_time': ct_str,
        })
    except (json.JSONDecodeError, ValueError):
      pass
  proc.wait()
  # Buildbucket returns newest first; reverse so order is chronological.
  builds.reverse()
  return builds


def QueryResultDBForBuilds(build_ids, batch_size=25):
  """Queries ResultDB in batches and yields (build_id, test_result) tuples."""
  for i in range(0, len(build_ids), batch_size):
    batch = build_ids[i:i + batch_size]
    inv_args = [f'build-{bid}' for bid in batch]
    cmd = ['rdb', 'query', '-json', '-tr-fields', 'testId,duration,variant'
          ] + inv_args
    proc = subprocess.Popen(
        cmd, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
    for line in proc.stdout:
      line = line.strip()
      if not line:
        continue
      try:
        data = json.loads(line)
        tr = data.get('testResult')
        inv_id = data.get('invocationId', '').replace('build-', '')
        if tr and inv_id:
          yield inv_id, tr
      except json.JSONDecodeError:
        pass
    proc.wait()


def ExtractTestData(build_ids, verbose=False):
  """Collects suite sums and test-level durations across `build_ids`."""
  # build_id -> suite -> total_duration
  suite_totals = defaultdict(lambda: defaultdict(float))
  # build_id -> suite -> test_id -> duration
  test_timings = defaultdict(lambda: defaultdict(dict))

  total_builds = len(build_ids)
  if verbose:
    print(
        f'Querying ResultDB for {total_builds} builds...',
        file=sys.stderr,
        flush=True)

  for bid, tr in QueryResultDBForBuilds(build_ids):
    variant = tr.get('variant', {}).get('def', {})
    suite = variant.get('test_suite', 'unknown')
    test_id = tr.get('testId', 'unknown')
    dur_str = tr.get('duration', '0s')
    try:
      dur = float(dur_str.rstrip('s'))
    except ValueError:
      dur = 0.0

    suite_totals[bid][suite] += dur
    test_timings[bid][suite][test_id] = dur

  return suite_totals, test_timings


def DetectSuiteSteps(runs,
                     suite_totals,
                     threshold_pct=15.0,
                     min_delta=2.0,
                     persistence_runs=2,
                     suite_filters=None):
  """Detects persistent step functions in suite durations.

  A step occurs at index `i` if the median of `runs[i : i + 1 +
  persistence_runs]` differs from the pre-change baseline (median of
  `runs[i - 3 : i]`) by at least `threshold_pct` and `min_delta` seconds,
  and every run in the post window maintains that shift.
  """
  all_suites = sorted(
      set().union(*(suite_totals[r['id']].keys() for r in runs)))
  if suite_filters:
    all_suites = [
        s for s in all_suites if any(sf in s.lower() for sf in suite_filters)
    ]
  step_events = []

  for suite in all_suites:
    # Filter to runs where this suite had test results.
    suite_runs = [r for r in runs if suite in suite_totals[r['id']]]
    if len(suite_runs) < 3 + 1 + persistence_runs:
      continue

    durations = [suite_totals[r['id']][suite] for r in suite_runs]
    idx = 3
    limit = len(suite_runs) - (1 + persistence_runs)

    while idx <= limit:
      pre_window = durations[idx - 3:idx]
      post_window = durations[idx:idx + 1 + persistence_runs]

      m_pre = sorted(pre_window)[len(pre_window) // 2]
      m_post = sorted(post_window)[len(post_window) // 2]

      delta = m_post - m_pre
      pct = (delta / m_pre * 100.0) if m_pre > 0.0 else 0.0

      if abs(pct) >= threshold_pct and abs(delta) >= min_delta:
        if delta > 0:
          # Regression: all post-runs must remain elevated.
          min_allowed = m_pre * (1.0 + (threshold_pct / 200.0))
          if all(d >= min_allowed for d in post_window):
            step_events.append({
                'type': 'REGRESSION',
                'suite': suite,
                'run_index': idx,
                'trigger_run': suite_runs[idx],
                'prev_run': suite_runs[idx - 1],
                'future_runs': suite_runs[idx + 1:idx + 1 + persistence_runs],
                'm_pre': m_pre,
                'm_post': m_post,
                'delta': delta,
                'pct': pct,
            })
            idx += 1 + persistence_runs
            continue
        else:
          # Improvement: all post-runs must remain lower.
          max_allowed = m_pre * (1.0 - (threshold_pct / 200.0))
          if all(d <= max_allowed for d in post_window):
            step_events.append({
                'type': 'IMPROVEMENT',
                'suite': suite,
                'run_index': idx,
                'trigger_run': suite_runs[idx],
                'prev_run': suite_runs[idx - 1],
                'future_runs': suite_runs[idx + 1:idx + 1 + persistence_runs],
                'm_pre': m_pre,
                'm_post': m_post,
                'delta': delta,
                'pct': pct,
            })
            idx += 1 + persistence_runs
            continue
      idx += 1

  return step_events


def FindCulpritTests(step_event,
                     test_timings,
                     top_n=5,
                     test_threshold_pct=30.0,
                     test_min_delta=0.2):
  """Finds individual tests that persistently shifted across the step."""
  suite = step_event['suite']
  prev_id = step_event['prev_run']['id']
  trigger_id = step_event['trigger_run']['id']
  future_ids = [r['id'] for r in step_event['future_runs']]

  prev_tests = test_timings[prev_id].get(suite, {})
  post_ids = [trigger_id] + future_ids

  candidates = []
  is_regression = step_event['type'] == 'REGRESSION'

  for test_id, t_pre in prev_tests.items():
    # Test must exist in all post runs.
    if not all(test_id in test_timings[pid].get(suite, {}) for pid in post_ids):
      continue

    post_durs = [test_timings[pid][suite][test_id] for pid in post_ids]
    m_test_post = sorted(post_durs)[len(post_durs) // 2]
    t_delta = m_test_post - t_pre
    t_pct = (t_delta / t_pre * 100.0) if t_pre > 0.0 else 0.0

    if abs(t_pct) >= test_threshold_pct and abs(t_delta) >= test_min_delta:
      if is_regression and t_delta > 0:
        candidates.append({
            'test_id': test_id,
            'pre_dur': t_pre,
            'post_durs': post_durs,
            'm_post': m_test_post,
            'delta': t_delta,
            'pct': t_pct,
        })
      elif not is_regression and t_delta < 0:
        candidates.append({
            'test_id': test_id,
            'pre_dur': t_pre,
            'post_durs': post_durs,
            'm_post': m_test_post,
            'delta': t_delta,
            'pct': t_pct,
        })

  # Rank by absolute delta descending.
  candidates.sort(key=lambda x: abs(x['delta']), reverse=True)
  return candidates[:top_n]


def AnalyzeBuilder(builder,
                   since_dt,
                   until_dt,
                   threshold_pct,
                   min_delta,
                   persistence_runs,
                   top_n_culprits,
                   suite_filters=None,
                   verbose=False):
  """Fetches and evaluates performance step functions for `builder`."""
  if verbose:
    print(
        f'Fetching builds for {builder} between {since_dt.isoformat()} '
        f'and {until_dt.isoformat()}...',
        file=sys.stderr,
        flush=True)

  builds = GetBuildsForBuilder(builder, since_dt, until_dt)
  if len(builds) < 3 + 1 + persistence_runs:
    if verbose:
      print(
          f'Insufficient builds found for {builder} ({len(builds)} builds).',
          file=sys.stderr)
    return []

  build_ids = [b['id'] for b in builds]
  suite_totals, test_timings = ExtractTestData(build_ids, verbose=verbose)

  step_events = DetectSuiteSteps(
      runs=builds,
      suite_totals=suite_totals,
      threshold_pct=threshold_pct,
      min_delta=min_delta,
      persistence_runs=persistence_runs,
      suite_filters=suite_filters)

  results = []
  for step in step_events:
    culprits = FindCulpritTests(
        step_event=step, test_timings=test_timings, top_n=top_n_culprits)
    results.append({
        'builder': builder,
        'step': step,
        'culprits': culprits,
    })

  return results


def FormatEventText(event):
  """Formats a single step function event for text display."""
  builder = event['builder']
  step = event['step']
  culprits = event['culprits']
  trigger = step['trigger_run']
  prev = step['prev_run']
  future = step['future_runs']

  stype = step['type']
  sign = '+' if step['delta'] > 0 else ''
  header = (f'=== [{stype}] builder: {builder} | suite: {step["suite"]} ===\n'
            f'  Trigger Build: #{trigger.get("number", "unknown")} '
            f'(commit: {trigger.get("commit", "unknown")[:10]})\n'
            f'  Pre Build:     #{prev.get("number", "unknown")} '
            f'(commit: {prev.get("commit", "unknown")[:10]})\n'
            f'  Date:          {trigger.get("create_time", "unknown")}\n'
            f'  Suite Shift:   {step["m_pre"]:.2f}s -> {step["m_post"]:.2f}s '
            f'({sign}{step["pct"]:.1f}%, {sign}{step["delta"]:.2f}s)\n'
            f'  Persisted in:  ' +
            ', '.join(f'#{r.get("number", "?")}' for r in future))

  lines = [header]
  if culprits:
    lines.append('  Culprit Tests:')
    for c in culprits:
      csign = '+' if c['delta'] > 0 else ''
      post_str = ', '.join(f'{d:.2f}s' for d in c['post_durs'])
      lines.append(f'    - {c["test_id"]}\n'
                   f'        duration: {c["pre_dur"]:.2f}s -> ({post_str}) '
                   f'[{csign}{c["pct"]:.1f}%, {csign}{c["delta"]:.2f}s]')
  else:
    lines.append('  Culprit Tests: (diffuse across entire suite)')

  return '\n'.join(lines)


def main():
  parser = argparse.ArgumentParser(
      description='Find performance step functions across CI builders.')
  parser.add_argument(
      '--since',
      help='Start date/time in ISO-8601 format (e.g. "2026-09-14" or '
      '"2026-09-14T00:00:00Z"). Defaults to 7 days ago.')
  parser.add_argument(
      '--until',
      help='End date/time in ISO-8601 format (e.g. "2026-09-21" or '
      '"2026-09-21T23:59:59Z"). Defaults to current time.')
  parser.add_argument(
      '--builder',
      '-b',
      help='Specific CI builder to inspect (e.g. "linux", or comma-separated '
      'list). Defaults to "linux" if omitted and --all-builders is not set.')
  parser.add_argument(
      '--all-builders',
      action='store_true',
      help='Inspect all active CI builders in pdfium/ci.')
  parser.add_argument(
      '--threshold',
      type=float,
      default=15.0,
      help='Relative threshold percentage to flag a step function '
      '(default: 15.0)')
  parser.add_argument(
      '--min-delta',
      type=float,
      default=2.0,
      help='Minimum absolute change in seconds to flag a step function '
      '(default: 2.0)')
  parser.add_argument(
      '--persistence',
      type=int,
      default=2,
      help='Number of future runs required to confirm persistence (default: 2)')
  parser.add_argument(
      '--top-culprits',
      type=int,
      default=5,
      help='Number of individual culprit tests to report per step (default: 5)')
  parser.add_argument(
      '--suite',
      '-s',
      help='Filter to specific test suite(s), comma-separated or substring '
      '(e.g. "unittest", "corpus", "pixel", "embedder")')
  parser.add_argument(
      '--unittest',
      '--unittests',
      action='store_true',
      help='Shortcut to filter for unit tests')
  parser.add_argument(
      '--corpus',
      action='store_true',
      help='Shortcut to filter for corpus tests')
  parser.add_argument(
      '--pixel', action='store_true', help='Shortcut to filter for pixel tests')
  parser.add_argument(
      '--embeddertest',
      '--embeddertests',
      action='store_true',
      help='Shortcut to filter for embedder tests')
  parser.add_argument(
      '--javascript',
      action='store_true',
      help='Shortcut to filter for javascript tests')
  parser.add_argument(
      '--json', action='store_true', help='Output results as JSON')
  parser.add_argument(
      '--verbose',
      '-v',
      action='store_true',
      help='Print verbose progress messages')

  args = parser.parse_args()

  now = datetime.now(timezone.utc)
  if args.until:
    try:
      until_dt = ParseISO8601(args.until, is_until=True)
    except ValueError as e:
      print(f'Error: Invalid ISO-8601 format for --until: {e}', file=sys.stderr)
      return 1
  else:
    until_dt = now

  if args.since:
    try:
      since_dt = ParseISO8601(args.since, is_until=False)
    except ValueError as e:
      print(f'Error: Invalid ISO-8601 format for --since: {e}', file=sys.stderr)
      return 1
  else:
    since_dt = now - timedelta(days=7)

  if since_dt >= until_dt:
    print(
        'Error: --since date must be earlier than --until date.',
        file=sys.stderr)
    return 1

  suite_filters = []
  if args.suite:
    suite_filters.extend(
        [s.strip().lower() for s in args.suite.split(',') if s.strip()])
  if args.unittest:
    suite_filters.append('unittest')
  if args.corpus:
    suite_filters.append('corpus')
  if args.pixel:
    suite_filters.append('pixel')
  if args.embeddertest:
    suite_filters.append('embedder')
  if args.javascript:
    suite_filters.append('javascript')

  if args.all_builders:
    builders = GetCIBuilders()
  elif args.builder:
    builders = [b.strip() for b in args.builder.split(',') if b.strip()]
  else:
    builders = ['linux']

  if not builders:
    print('Error: No builders specified or found.', file=sys.stderr)
    return 1

  if not args.json:
    print(f'Analyzing builds from {since_dt.isoformat()} to '
          f'{until_dt.isoformat()} for builders: {", ".join(builders)}')
    if suite_filters:
      print(f'Suite filters: {", ".join(suite_filters)}')
    print(f'Threshold: {args.threshold}%, Min Delta: {args.min_delta}s, '
          f'Persistence: {args.persistence} future runs\n')

  all_events = []
  for b in builders:
    events = AnalyzeBuilder(
        builder=b,
        since_dt=since_dt,
        until_dt=until_dt,
        threshold_pct=args.threshold,
        min_delta=args.min_delta,
        persistence_runs=args.persistence,
        top_n_culprits=args.top_culprits,
        suite_filters=suite_filters,
        verbose=args.verbose)
    all_events.extend(events)

  if args.json:
    json_output = []
    for event in all_events:
      step = event['step']
      json_output.append({
          'builder': event['builder'],
          'type': step['type'],
          'suite': step['suite'],
          'trigger_build_number': step['trigger_run'].get('number'),
          'trigger_build_id': step['trigger_run'].get('id'),
          'trigger_commit': step['trigger_run'].get('commit'),
          'trigger_time': step['trigger_run'].get('create_time'),
          'pre_build_number': step['prev_run'].get('number'),
          'pre_commit': step['prev_run'].get('commit'),
          'median_pre_seconds': step['m_pre'],
          'median_post_seconds': step['m_post'],
          'delta_seconds': step['delta'],
          'percent_change': step['pct'],
          'future_build_numbers': [
              r.get('number') for r in step['future_runs']
          ],
          'culprits': event['culprits'],
      })
    print(json.dumps(json_output, indent=2))
    return 0

  if not all_events:
    print('No persistent performance step functions detected.')
    return 0

  for event in all_events:
    print(FormatEventText(event))
    print()

  print(f'Total step events found: {len(all_events)}')
  return 0


if __name__ == '__main__':
  sys.exit(main())
