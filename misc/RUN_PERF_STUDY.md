```
# -----------------------------------------------------------------------------------
# pacino against TAGE192, per group and all 105
#
# This compares PERF-006's baseline against TAGE192, by trace group and over 
# all 105 traces.
#
# 1. Reads three files:
#    - perf/cbp2025_rv_rerun.csv: TAGE192's 50Perc MPKI per trace, from the rows where
#      predictor is tage192. This file also gives each trace's group.
#    - perf/studies/perf005_twin.csv: the twin's 50Perc MPKI per trace (pacino's TAGE
#      run alone in the CBP framework).
#    - perf/studies/perf006_baseline.csv: pacino's 50PercMpkiCond per trace, from the
#      rows where study_set is baseline. The oracle rows are skipped unless you pass
#      --set.
# 2. Checks that each source has exactly 105 traces, and stops with an error if not.
# 3. Averages each predictor's per-trace values within each group (compress, fp, infra,
#    int, media, web), then over all 105. These are plain means of the trace values,
#    not totals.
# 4. Prints one markdown table, one row per group plus "all". The columns are:
#    - TAGE192, twin and pacino: the three means.
#    - twin - TAGE192: the cost of TAGE's own size, layout and rules.
#    - pacino - twin: what the rest of pacino's front end adds.
#    - pacino - TAGE192: the total gap.
#    - pacino / TAGE192: the ratio.
#
# Every number in the table except the last column is in MPKI: conditional-branch
# mispredictions per 1,000 instructions. The last column, pacino / TAGE192, is a
# ratio and has no unit.
#
# - "50Perc" means the second half of each trace. The count covers the trailing
#   1e6-instruction epochs from the trace's midpoint on. The predictor still trains
#   from the start of the trace, so the first half acts as warm-up. This is CBP's own
#   rule, which the harness copies exactly (perf_decisions.md PF-7; half() at
#   perf/src/harness/perf_fe.cc:720).
# - Only conditional branches count. Pacino's column is 50PercMpkiCond (conditional
#   mispredicts / instructions x 1000). TAGE192's 50PercMPKI already counts only
#   conditional branches (PF-1), so the two compare like for like.
# - Each cell is a mean of per-trace values. It averages each trace's own MPKI over the
#   group's traces, or over all 105. It is not total mispredicts divided by total
#   instructions, so every trace weighs the same however long it is.
# - The difference columns are in the same unit. For example, pacino - TAGE192 = 4.3055
#   means pacino makes about 4.3 more conditional mispredictions per 1,000
#   instructions, averaged over the traces.
#
#
#  The twin is a copy of pacino's TAGE predictor, run by itself inside the CBP 2025
#  framework, the same harness that runs TAGE192. PERF-005 built it to split pacino's
#  gap to TAGE192 into two parts (perf_decisions.md PF-10).
#
#  - Kept from pacino: the TAGE tables, index and tag hashes, and update rules (R4
#    included).
#  - Left out: everything else in pacino's front end. That means no FTB, no SC, no loop
#    predictor and no fast path. It also has no FTQ and no pipelined history.
#  - How it trains: CBP's way. Each branch updates the predictor the moment it 
#    resolves.
#    Pacino as built trains later, at resolve, with the delay that brings.
#  - What it sees: CBP hands it every conditional branch. Real pacino only predicts a
#    branch the FTB holds, and treats one the FTB misses as falling through.
#
#  So the table splits the gap like this:
#
#  ┌───────────┬────────┬──────────────────────────────────────────────────────────┐
#  │   step    │  all   │                     what it measures                     │
#  │           │  105   │                                                          │
#  ├───────────┼────────┼──────────────────────────────────────────────────────────┤
#  │ twin -    │ 1.9810 │ TAGE itself: pacino's TAGE size, layout and rules        │
#  │ TAGE192   │        │ against TAGE192's, in the same framework                 │
#  ├───────────┼────────┼──────────────────────────────────────────────────────────┤
#  │ pacino -  │        │ the rest of pacino's front end around TAGE: FTB misses,  │
#  │ twin      │ 2.3245 │ SC and the loop predictor, training at resolve, the      │
#  │           │        │ pipelined history                                        │
#  └───────────┴────────┴──────────────────────────────────────────────────────────┘
#
# -----------------------------------------------------------------------------------
python3 tools/perf_vs_tage.py perf/studies/perf006_baseline.csv


# -----------------------------------------------------------------------------------
# the same, plus a before/after column (here R8 against the baseline)
# -----------------------------------------------------------------------------------
python3 tools/perf_vs_tage.py perf/studies/perf006_r8.csv --old perf/studies/perf006_baseline.csv

# -----------------------------------------------------------------------------------
# add one row per trace
# -----------------------------------------------------------------------------------
python3 tools/perf_vs_tage.py perf/studies/perf006_baseline.csv --per-trace

# -----------------------------------------------------------------------------------
# read the oracle rows instead of the baseline rows
#
#  The oracle is a mode of the perf harness, the --oracle flag on perf_fe, in which
#  every prediction the FTB makes is forced correct. It is the baseline_oracle set in
#  each study CSV. Jeff asked for it in session-086, PERF-003 built it, and it is
#  defined in perf_decisions.md PF-11 (around lines 644-692).
#
#  How it works
#  - For each FTQ entry that is on the trace's path, the harness wrapper (perf_top)
#    overwrites the predictors' outputs with the trace's real direction and target.
#    This covers the uBTB, loop predictor, TAGE, SC, FTB direction and targets, the 
#    RAS, and ITTAGE.
#  - The overwrite is a SystemVerilog force by hierarchical reference, so no file under
#    rtl/ changes.
#
#  What it measures
#  - Mispredicts left over. Any branch the FTB holds in a slot can't mispredict, which
#    is why err_orc_slot_mispred must be 0 on oracle rows. What remains are branches the
#    FTB doesn't hold at all, cold or capacity misses. So the oracle set's MPKI (0.8651
#    conditional at the PERF-006 baseline) is the part of pacino's error that comes
#    from FTB misses, not from the direction predictors.
#  - A cycle ceiling. The oracle rows' cycles are the front end with direction and
#    target perfect. The baseline set's cycles minus the oracle set's are what
#    misprediction costs: 1,908,220,205 - 1,650,076,950 at the PERF-006 baseline.
#
#  What it means in the TAGE192 table
#  - With --set baseline_oracle, the "pacino" column becomes that miss-only floor.
#  - It also serves as one of PF-11's harness checks, so every study runs both sets.
#
# re: 50Perc
#
# Training never stops. The predictor learns from the first instruction to the last.
# The first half just isn't counted, so it acts as warm-up, and nothing resets at the
# midpoint.
#
# The cut falls on a 1e6-instruction epoch boundary, not exactly at 50%. half()
# (perf/src/harness/perf_fe.cc:720) adds up whole epochs backwards from the end of the
# trace. It stops at the first epoch that takes the total past half the trace's
# instructions. So the measured part is slightly more than half, by up to one epoch.
#
# The name "50Perc" is CBP 2025's own. Its reference results report the full trace and
# a set of 50Perc columns, and the harness copies that epoch rule exactly so pacino's
# numbers compare like for like (perf_decisions.md PF-7). The full-trace numbers are in
# the same rows without the prefix (mispred_cond and so on), counted from the first
# instruction with no warm-up.
#
# Table
#
#  The table sets pacino with its FTB-held branches forced correct (all: 1.0537)
#  beside TAGE192 and the twin predicting for real. The comparison columns don't mean
#  what their headers say:
#
#  - pacino - twin and pacino - TAGE192 come out negative (-4.3265 and -2.3455) because
#    pacino is being given the answers, not because it beats TAGE192.
#  - pacino / TAGE192 (0.31) is, for the same reason, not a ratio of predictor quality.
#
# TAGE192 - TAGE192's real 50Perc conditional MPKI per group 
# twin    - pacino's TAGE alone, in software, predicting for real
# pacino  - RTL pacino with FTB-held branches always correct.
#
# TAGE192 - TAGE192's real 50Perc conditional MPKI per group
# twin    - pacino's TAGE alone, in software (CBP framework), predicting for real
# pacino  - RTL pacino, FTB-held branches forced correct (oracle); what
#           remains is FTB misses

# -----------------------------------------------------------------------------------
python3 tools/perf_vs_tage.py perf/studies/perf006_baseline.csv --set baseline_oracle

```
