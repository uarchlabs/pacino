#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Jeff Nye, uarchlabs.com
# SPDX-FileCopyrightText: 2026 Jeff Nye <jeff@uarchlabs.com>
#
# tools/perf_vs_tage.py -- conditional-branch accuracy report: every CBP
# predictor of the reference rerun, the software twin, and any number of
# pacino study columns, per trace group, for all 105 traces, and
# optionally per trace (perf_decisions.md PF-1, PF-10).
#
# Usage, from the repository root:
#   python3 tools/perf_vs_tage.py [--pacino NAME=FILE[:SET]]...
#       [--cbp all|P1,P2,...] [--no-twin] [--ref P] [--metric 50perc|full]
#       [--per-trace] [--no-ratio]
#
# Columns:
#   CBP predictors  perf/cbp2025_rv_rerun.csv, one per predictor
#                   (--cbp all: every one in the file). 50PercMPKI, or
#                   MPKI with --metric full.
#   twin            perf/studies/perf005_twin.csv, predictor pacino_twin
#                   (pacino's TAGE alone; no SC, no loop predictor).
#   pacino columns  --pacino NAME=FILE[:SET], repeatable; SET defaults to
#                   baseline. 50PercMpkiCond, or mpki_cond with --metric
#                   full. A column whose SET contains "oracle" is an
#                   ORACLE column (every FTB-held branch forced correct,
#                   PF-11): it is marked (oracle) and left out of the
#                   ratio table, since it is not a real prediction.
#   Default with no --pacino: pacino=perf/studies/perf006_baseline.csv
#   and oracle=perf/studies/perf006_baseline.csv:baseline_oracle.
#
# Units: conditional-branch mispredictions per 1000 instructions. 50perc
# is CBP's rule: the trailing 1e6-instruction epochs from the trace's
# midpoint, the predictor trained from the start (PF-7). Each group value
# is the mean of the per-trace values, not a ratio of totals.
#
# Tables printed (markdown):
#   1. MPKI per group and all, one column per predictor.
#   2. Ratio to --ref (default tage192) per group and all, oracle
#      columns omitted; the whole table omitted with --no-ratio.
#   3. With --per-trace: MPKI per trace, grouped.
# A predictor with any failed rerun row (Status not Pass) is left out of
# every table and named in a note, since its mean would not be over the
# same traces. Every column must cover the same 105 traces; the tool
# stops otherwise.
#
# Examples:
#   python3 tools/perf_vs_tage.py
#   python3 tools/perf_vs_tage.py --per-trace > report.md
#   python3 tools/perf_vs_tage.py --cbp tage192,cbp2016,seznec \
#     --pacino base=perf/studies/perf006_baseline.csv \
#     --pacino r8=perf/studies/perf006_r8.csv \
#     --pacino r8_orc=perf/studies/perf006_r8.csv:baseline_oracle
import argparse
import csv
import sys

REF = 'perf/cbp2025_rv_rerun.csv'
TWIN = 'perf/studies/perf005_twin.csv'
GROUPS = ['compress', 'fp', 'infra', 'int', 'media', 'web']
NTRACES = 105
DEFAULT_PACINO = [
    'pacino=perf/studies/perf006_baseline.csv',
    'oracle=perf/studies/perf006_baseline.csv:baseline_oracle',
]


def rows(path):
  try:
    with open(path) as f:
      return list(csv.DictReader(f))
  except OSError as e:
    sys.exit('cannot read %s: %s' % (path, e))


class Col:
  """One predictor column: per-trace MPKI keyed by bare trace name."""

  def __init__(self, name, vals, oracle=False, source=''):
    self.name = name
    self.vals = vals
    self.oracle = oracle
    self.source = source

  @property
  def label(self):
    tag = self.oracle and 'oracle' not in self.name
    return self.name + (' (oracle)' if tag else '')


def cbp_cols(path, preds, metric, notes):
  key = '50PercMPKI' if metric == '50perc' else 'MPKI'
  by = {}
  bad = set()
  for r in rows(path):
    p = r['predictor']
    if r['Status'] != 'Pass':
      bad.add(p)
    by.setdefault(p, {})[r['trace']] = float(r[key])
  order = sorted(by) if preds == 'all' else preds.split(',')
  out = []
  for p in order:
    if p not in by:
      sys.exit('%s: no predictor %s (have %s)'
               % (path, p, ', '.join(sorted(by))))
    if p in bad:
      notes.append('%s left out: failed rerun rows in %s' % (p, path))
      continue
    out.append(Col(p, by[p], source=path))
  return out


def pacino_col(spec, metric):
  if '=' not in spec:
    sys.exit('--pacino wants NAME=FILE[:SET], got %s' % spec)
  name, rest = spec.split('=', 1)
  path, _, sset = rest.partition(':')
  sset = sset or 'baseline'
  key = '50PercMpkiCond' if metric == '50perc' else 'mpki_cond'
  vals = {r['trace'].split('/')[-1]: float(r[key])
          for r in rows(path) if r['study_set'] == sset}
  if not vals:
    sys.exit('%s: no rows in study_set %s' % (path, sset))
  return Col(name, vals, oracle='oracle' in sset,
             source='%s:%s' % (path, sset))


def mean(col, grp, g):
  v = [x for t, x in col.vals.items() if g == 'all' or grp[t] == g]
  return sum(v) / len(v)


def table(head, body):
  print('| ' + ' | '.join(head) + ' |')
  print('|---|' + '---:|' * (len(head) - 1))
  for r in body:
    print('| ' + ' | '.join(r) + ' |')


def main():
  ap = argparse.ArgumentParser(
      description='CBP predictors, twin and pacino: conditional MPKI')
  ap.add_argument('--pacino', action='append', metavar='NAME=FILE[:SET]',
                  help='a pacino study column; repeatable')
  ap.add_argument('--cbp', default='all',
                  help='CBP predictors: all, or a comma list')
  ap.add_argument('--no-twin', action='store_true', help='omit the twin')
  ap.add_argument('--ref', default='tage192',
                  help='predictor the ratio table divides by')
  ap.add_argument('--metric', choices=['50perc', 'full'], default='50perc')
  ap.add_argument('--per-trace', action='store_true',
                  help='add a per-trace table')
  ap.add_argument('--no-ratio', action='store_true',
                  help='omit the ratio table')
  a = ap.parse_args()

  notes = []
  ref_rows = rows(REF)
  grp = {r['trace']: r['group'] for r in ref_rows}
  cols = cbp_cols(REF, a.cbp, a.metric, notes)
  if not a.no_twin:
    tw = [c for c in cbp_cols(TWIN, 'pacino_twin', a.metric, notes)]
    for c in tw:
      c.name = 'twin'
    cols += tw
  for spec in (a.pacino or DEFAULT_PACINO):
    cols.append(pacino_col(spec, a.metric))

  traces = set(grp)
  if len(traces) != NTRACES:
    sys.exit('%s: %d traces, expected %d' % (REF, len(traces), NTRACES))
  for c in cols:
    if set(c.vals) != traces:
      sys.exit('%s (%s): %d traces, not the reference %d'
               % (c.name, c.source, len(c.vals), NTRACES))

  # Two columns equal on every trace are almost surely one predictor
  # run twice (cai and jimenez in the rerun share one binary).
  for i, c in enumerate(cols):
    for d in cols[i + 1:]:
      if c.vals == d.vals:
        notes.append('%s and %s are identical on every trace: likely the'
                     ' same predictor' % (c.name, d.name))

  what = ('50Perc conditional MPKI' if a.metric == '50perc'
          else 'full-trace conditional MPKI')
  print('## %s, mean of the per-trace values' % what)
  print()
  head = ['group'] + [c.label for c in cols]
  body = [[g] + ['%.4f' % mean(c, grp, g) for c in cols]
          for g in GROUPS + ['all']]
  table(head, body)

  if not a.no_ratio:
    refc = [c for c in cols if c.name == a.ref and not c.oracle]
    if not refc:
      notes.append('ratio table omitted: --ref %s is not a real column'
                   % a.ref)
    else:
      r0 = refc[0]
      real = [c for c in cols if not c.oracle]
      print()
      print('## Ratio to %s (oracle columns omitted)' % a.ref)
      print()
      body = []
      for g in GROUPS + ['all']:
        base = mean(r0, grp, g)
        body.append([g] + ['%.2f' % (mean(c, grp, g) / base) if base
                           else 'n/a' for c in real])
      table(['group'] + [c.label for c in real], body)

  if a.per_trace:
    print()
    print('## %s per trace' % what)
    print()
    body = []
    for t in sorted(traces, key=lambda k: (grp[k], k)):
      body.append([t] + ['%.4f' % c.vals[t] for c in cols])
    table(['trace'] + [c.label for c in cols], body)

  print()
  print('Sources: %s (CBP)%s; %s.' % (
      REF, '' if a.no_twin else ', %s (twin)' % TWIN,
      '; '.join('%s = %s' % (c.name, c.source) for c in cols
                if c.source not in (REF, TWIN))))
  print('TAGE192 and cbp2016 are TAGE-SC-L (192 KB and 64 KB); the twin is'
        ' pacino\'s TAGE alone.')
  for n in notes:
    print('Note: %s.' % n)


if __name__ == '__main__':
  main()
