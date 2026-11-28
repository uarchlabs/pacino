#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Jeff Nye, uarchlabs.com
# SPDX-FileCopyrightText: 2026 Jeff Nye <jeff@uarchlabs.com>
#
# tools/perf_rerun_merge.py -- replace one predictor's rows of the
# reference rerun table (perf/cbp2025_rv_rerun.csv, perf_decisions.md
# PF-1) with the rows of a separate rerun of that predictor, made with
# tools/perf_rerun.py --only PRED --out NEW_CSV.
#
# Usage, from the repository root:
#   python3 tools/perf_rerun_merge.py PRED NEW_CSV [MAIN_CSV] [--write]
#
# MAIN_CSV defaults to perf/cbp2025_rv_rerun.csv. Without --write the
# tool only checks and reports; with --write it rewrites MAIN_CSV in
# place, so keep a copy first. The columns and the order of the other
# predictors' rows are kept; PRED's rows take the place of the old ones,
# sorted by set, group and trace as perf_rerun.py sorts them.
#
# It stops, writing nothing, when:
#   - the two tables' columns differ;
#   - NEW_CSV has rows for any predictor other than PRED;
#   - the (set, group, trace) rows of NEW_CSV are not those of PRED in
#     MAIN_CSV;
#   - any new row's Status is not Pass;
#   - the new rows come from more than one binary (bin_sha256).
#
# It reports the old and new binary sha, how many rows keep the same
# MispBr, the old and new mean 50PercMPKI, and how many orig rows equal
# the golden results.
#
# Example (the jimenez fix, tools/cbp2025 jimenez/sources.mk):
#   python3 tools/perf_rerun.py --plan full --only jimenez \
#     --out perf/cbp2025_rv_rerun_jimenez.csv \
#     --logs ../cbp_traces_rv/rerun_jimenez
#   python3 tools/perf_rerun_merge.py jimenez \
#     perf/cbp2025_rv_rerun_jimenez.csv
#   cp perf/cbp2025_rv_rerun.csv perf/cbp2025_rv_rerun.pre_jimenez.csv
#   python3 tools/perf_rerun_merge.py jimenez \
#     perf/cbp2025_rv_rerun_jimenez.csv --write
import csv
import sys

MAIN = 'perf/cbp2025_rv_rerun.csv'


def load(path):
  try:
    with open(path, newline='') as f:
      r = csv.DictReader(f)
      return r.fieldnames, list(r)
  except OSError as e:
    sys.exit('cannot read %s: %s' % (path, e))


def key(r):
  return (r['set'], r['group'], r['trace'])


def mean50(rows):
  return sum(float(r['50PercMPKI']) for r in rows) / len(rows)


def main():
  argv = sys.argv[1:]
  write = '--write' in argv
  args = [a for a in argv if a != '--write']
  if len(args) not in (2, 3):
    sys.exit('usage: perf_rerun_merge.py PRED NEW_CSV [MAIN_CSV] '
             '[--write]')
  pred, new_path = args[0], args[1]
  main_path = args[2] if len(args) == 3 else MAIN

  mcols, mrows = load(main_path)
  ncols, nrows = load(new_path)
  if mcols != ncols:
    sys.exit('column mismatch:\n  %s: %s\n  %s: %s'
             % (main_path, mcols, new_path, ncols))
  if not nrows:
    sys.exit('%s has no rows' % new_path)

  other = {r['predictor'] for r in nrows} - {pred}
  if other:
    sys.exit('%s has rows for other predictors: %s'
             % (new_path, ', '.join(sorted(other))))
  old = [r for r in mrows if r['predictor'] == pred]
  if not old:
    sys.exit('%s has no rows for %s' % (main_path, pred))
  if sorted(map(key, old)) != sorted(map(key, nrows)):
    sys.exit('trace sets differ: %s has %d %s rows, %s has %d'
             % (main_path, len(old), pred, new_path, len(nrows)))
  bad = [r['group'] + '/' + r['trace'] for r in nrows
         if r['Status'] != 'Pass']
  if bad:
    sys.exit('%d new rows not Pass: %s' % (len(bad), ' '.join(bad[:10])))
  shas = {r['bin_sha256'] for r in nrows}
  if len(shas) != 1:
    sys.exit('new rows come from %d binaries' % len(shas))

  o = {key(r): r for r in old}
  same = sum(o[key(r)]['MispBr'] == r['MispBr'] for r in nrows)
  orig = [r for r in nrows if r['set'] == 'orig']
  ge = sum(r['golden_equal'] == '1' for r in orig)
  print('%s: %d rows; old sha %s, new sha %s' % (
      pred, len(nrows),
      ', '.join(s[:12] for s in sorted({r['bin_sha256'] for r in old})),
      next(iter(shas))[:12]))
  print('rows with unchanged MispBr: %d of %d' % (same, len(nrows)))
  print('mean 50PercMPKI: old %.4f, new %.4f'
        % (mean50(old), mean50(nrows)))
  print('orig rows equal to golden: %d of %d' % (ge, len(orig)))

  if not write:
    print('check only; pass --write to rewrite %s' % main_path)
    return 0

  first = next(i for i, r in enumerate(mrows) if r['predictor'] == pred)
  rest = [r for r in mrows if r['predictor'] != pred]
  merged = rest[:first] + sorted(nrows, key=key) + rest[first:]
  with open(main_path, 'w', newline='') as f:
    w = csv.DictWriter(f, fieldnames=mcols, lineterminator='\n')
    w.writeheader()
    w.writerows(merged)
  print('wrote %s, %d rows' % (main_path, len(merged)))
  return 0


if __name__ == '__main__':
  sys.exit(main())
