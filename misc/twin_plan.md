# Twin plan: a closer like-for-like comparison with TAGE192

For the PA, to turn into a task and its planning updates. Written in
session-087, after PERF-006.

## 1. The finding

TAGE192 is not a plain TAGE. It is the full TAGE-SC-L at a 192 KB budget:

- tools/cbp2025/entries/tage192/cond_branch_predictor_interface.cc:21
  includes cbp2016_tage_sc_l_192kb.h.
- That header enables, at lines 28-35: SC (the statistical corrector),
  IMLI, LOCALH, and inside LOCALH, LOOPPREDICTOR, LOCALS and LOCALT (the
  loop predictor and the second and third local histories).
- tools/cbp2025/README.md:30 describes the framework's own predictor as
  the CBP2016 winner, 64 KB TAGE-SC-L. Entrants may keep it and add up to
  128 KB, or use the whole 192 KB themselves. tage192 is the same code
  scaled to 192 KB. Diffing the defines of the two headers shows only
  table sizes and widths differ (LOGG 10 -> 11, TBITS 8 -> 10, LOGB 13
  -> 18, the SC and local table logs, LOGL 5 -> 8).

The twin (perf/src/twin/pacino_twin.h) is pacino's TAGE alone. Its
header says so: "What it is not: no SC, no loop predictor, no FTB." It
updates immediately, as CBP does.

So perf_decisions.md PF-10's first step mislabels what it measures:

```
  twin - TAGE192     1.9810  TAGE's size, layout and rules
```

That step is pacino's TAGE against a whole TAGE-SC-L. Besides TAGE's
size, layout and rules, it contains TAGE192's SC, IMLI, local
histories, loop predictor and a storage budget about 9x larger. The
second step, pacino - twin (2.3245 at the PERF-006 baseline), then
counts pacino's own SC and loop predictor as "the front end around
TAGE", although TAGE192 has both of those.

## 2. What differs between the twin and TAGE192 today

| dimension | twin (now) | TAGE192 | same? |
|---|---|---|---|
| framework, traces, 50Perc rule | CBP2025, 105 traces | same | yes |
| update timing | immediate, after each conditional | immediate | yes |
| tagged TAGE | T0 + T1-T4, 2048 x 16 b each (pacino_features.md 2.9) | bimodal 2^18 + 18 history lengths in banked tables (NHIST 36, NBANKLOW 10, NBANKHIGH 20, LOGG 11) | no |
| statistical corrector | none | yes: bias, global, path, IMLI and three local-history tables, variable thresholds | no |
| loop predictor | none | yes (LOGL 8, loops under 1K iterations) | no |
| storage | one copy of pacino's TAGE, 16.50 KB | 192 KB budget | no |

Pacino as built, one copy per prediction slot (pacino_features.md 2.9):

- TAGE 16.50 KB, SC 2.25 KB and loop 2.13 KB, so TAGE + SC + loop is
  20.88 KB per slot (41.75 KB for two slots).
- Pacino's SC has ST0-ST3 confidence tables and ST4, the BrIMLI table
  (sc_decisions.md 6). It has no local-history tables.

## 3. Proposed changes

### 3.1 A second twin: pacino's TAGE + SC + loop (the main change)

Build a twin of pacino's whole conditional direction predictor, as a
CBP2025 entry beside the existing one:

- Reuse the TAGE part of pacino_twin.h unchanged.
- Add pacino's SC, from its planning rules:
  - sc_decisions.md and sc_table_hash_rules.md;
  - ST0-ST3 and ST4 (BrIMLI), the BrIMLI register and mode;
  - the threshold and chooser rules;
  - R2 and R5 as accepted.
- Add pacino's loop predictor, from its planning rules, at its built
  size (256 entries).
- Add the final selection between TAGE, SC and the loop predictor as
  bp_cluster makes it, from the owning decision documents. The PA names
  which ones.
- Update immediately, as the existing twin does, so that the only
  difference from pacino as built stays the front end: the FTB, the FTQ,
  training at resolve and the pipelined history.
- Keep the existing TAGE-only twin. Both are needed: the step between
  them is what SC and the loop predictor add, inside the CBP framework.

Built from perf/src/twin, under perf/build (the Makefile's twin target
pattern), never in the tools/cbp2025 submodule, and run through
tools/perf_rerun.py as the existing twin is.

### 3.2 A size-matched reference (recommended)

TAGE192's 192 KB against pacino's 20.88 KB per slot mixes design with
budget. The same TAGE-SC-L code can be built at other sizes, because
the two shipped headers differ only in size defines:

- cbp2016 (64 KB TAGE-SC-L) is already in perf/cbp2025_rv_rerun.csv,
  50Perc conditional MPKI 3.7124 (mean of 105) against TAGE192's
  3.3992. Report it beside TAGE192 now; it costs nothing.
- Optionally, a copy of the header scaled to pacino's per-slot budget,
  about 20.88 KB, built as a perf/build entry (not in the submodule).
  The scaling choices (which table logs shrink) are the PA's to set,
  and the result should be checked with the header's own PRINTSIZE
  storage count.

### 3.3 A TAGE-only reference (optional)

To keep a true "TAGE against TAGE" step, build the TAGE192 code with SC
and LOCALH (so also LOOPPREDICTOR, LOCALS, LOCALT) and IMLI undefined,
again as a perf/build copy. The PA should first check that the header
compiles and predicts correctly with those switches off. Its comment at
line 28 ("8.2 % if TAGE alone") suggests the author used that
configuration.

## 4. The decomposition after the change

50Perc conditional MPKI, mean of the 105 traces:

```
  TAGE192 (TAGE-SC-L, 192 KB)
  [size-matched TAGE-SC-L, ~20.88 KB]           budget
  twin2 (pacino TAGE + SC + loop, immediate)    pacino's TAGE, SC, loop
                                                design and rules against
                                                TAGE-SC-L at equal size
  twin (pacino TAGE alone, immediate)           what pacino's SC and
                                                loop add (twin - twin2)
  pacino as built                               the front end: FTB
                                                misses, FTQ, training at
                                                resolve, pipelined
                                                history (pacino - twin2)
```

The bracketed step exists only if 3.2's scaled build is made. Without
it, twin2 - TAGE192 mixes design and budget, and the text should say
so.

## 5. Checks the task should carry

- THE TWIN CHECK (PF-11, perf_decisions.md:724) applies to twin2: every
  run passes in the CBP framework, 105 rows.
- Every rule twin2 implements is cited to its planning file and line,
  as pacino_twin.h does for TAGE.
- twin2 with SC and the loop predictor disabled at compile time must
  reproduce the existing twin's perf005_twin.csv exactly. This proves
  the shared TAGE part is unchanged.
- Any scaled TAGE-SC-L build reports its storage from PRINTSIZE, and
  that figure is recorded with its results.

## 6. Planning text affected (for the PA)

The mislabel, to correct when the task lands:

- perf_decisions.md PF-10, lines ~600-614: "twin - TAGE192 ... TAGE's
  size, layout and rules", and "fp off - twin ... what pacino adds
  around TAGE".
- planning/CLOSED_TECH_DEBT.md ~1588 (TD#218's closing text): "1.9810 is
  TAGE itself and 2.3481 the front end around it". A closed record:
  amend or annotate, Jeff's call.
- planning/PROJECT_STATUS.md:108 (THE TWIN). Accurate as worded, but
  read beside TAGE192 as the TAGE reference.
- PF-10's reference description (R, "TAGE192"): name it as TAGE-SC-L
  192 KB.

Not to change: prompts/PERF-005.md and prompts/PERF-006.md (historical
records). The code that describes the twin (perf/src/twin, perf/Makefile,
tools/perf_rerun.py) is accurate as written.

## 7. Questions for the PA and Jeff

1. Is the target equal design (twin2 against a size-matched TAGE-SC-L),
   equal budget, or both? This decides whether 3.2's scaled build is
   needed.
2. Is the TAGE-only reference (3.3) wanted, or does twin against twin2
   cover the SC and loop question well enough?
3. twin2 must make the TAGE/SC/loop selection exactly as bp_cluster
   does. Which decision documents own that selection?
4. Pacino has two copies of its predictor, each trained only by its own
   slot. twin2 models one copy, trained by every conditional, as the
   existing twin does. Keep that, or model the per-slot split?

## 8. Noticed, outside this plan

perf/cbp2025_rv_rerun.csv has Status Fail and all-zero counts on every
mose row (105 of 105), so mose's mean reads 0.0000. Any report over all
CBP predictors must exclude or flag it. Whether this is already known
(PF-1) is not checked here.

## 9. Jeff's answers (session-087)

These replace sections 3.2, 3.3 and 7 where they differ.

### 9.1 The goal

An accurate measure of the current pacino design against the CBP
entries: at N bits, what is the MPKI of a software twin with pacino's
own predictors. Every configuration reports its storage, N, from a
storage count, not an estimate.

- Budget is not the concern (section 7 question 1). The 192 KB limit is
  a competition rule that bounds software designs. The size-matched
  TAGE-SC-L build of 3.2 is not needed. cbp2016 (64 KB) stays in the
  report at no cost.
- No scaling now. The twin is the current design at its current sizes
  (20.88 KB per slot, 41.75 KB for two slots).
- No TAGE-only reference (section 7 question 2): 3.3 is dropped.
- The component set is pacino's own: TAGE, SC, loop predictor and the
  FTB fast path. TAGE-SC-L's extra parts (SC local-history tables and
  the rest) are a microarchitecture choice. Comparing pacino's SC
  against TAGE-SC-L as implemented is the comparison wanted. The twin
  does not gain parts pacino does not have.

### 9.2 One slot and two slots

The twin is built for both NUM_PRED_SLOTS=1 and NUM_PRED_SLOTS=2
(section 7 question 4).

- pacino converts to one slot with a parameter change. NUM_PRED_SLOTS
  is one global parameter: the FTQ, the FTB slots and the predictor
  copies are all sized by it. The 1P software twin matches the RTL
  built with NUM_PRED_SLOTS=1.
- No CBP entry predicts two branches at once. The framework cannot
  express it: tools/cbp2025/cbp.h:43, get_cond_dir_prediction(), is
  called once per conditional, with no fetch block. So CBP does not
  measure what two slots are for (two predictions per cycle). It does
  measure their cost in accuracy: in 2P each copy is trained only by
  its own slot's branches, and a branch's history can be split across
  both copies. 1P against 2P measures that cost.
- Slot assignment in the 2P twin (option A): the twin rebuilds fetch
  block formation and slot assignment in software from the FTB entry
  and block rules in the planning documents, with an ideal FTB (blocks
  form as the rules say, no capacity misses). The first branch of a
  block is slot 0 and the second slot 1. The same branch can fall in
  either slot depending on where its block starts, and so be predicted
  and trained by either copy; the twin must reproduce that. Not taken:
  replaying each branch's slot from an RTL run, which would put the
  FTB's real misses into the twin. The PA names the documents that own
  block formation and slot assignment.

### 9.3 Names

| name | what it is |
|---|---|
| pac_RTL_2P | pacino RTL as built, NUM_PRED_SLOTS=2 (perf006_baseline today) |
| pac_RTL_1P | pacino RTL built with NUM_PRED_SLOTS=1 |
| pac_SW_2P | twin2: TAGE + SC + loop + fast path, two copies, slot by option A |
| pac_SW_1P | twin2, one copy, trained by every conditional |
| pac_SW_TAGE | the existing twin (TAGE alone, one copy), kept under this name |

A size suffix may be added where it helps, for example
pac_SW_1P@21K.

## 10. On the PA's feedback (session-087)

### 10.1 The fast path

Agreed: twin_plan 3.1 left the fast path out of the selection. twin2
models it (section 9.1). Two refinements:

- The size argument should use the measured cost, not the share of
  mispredicts. PERF-005.md:278-279: of the 17,527,029 fast-path
  mispredicts, TAGE would have been right on 9,348,826 and wrong on
  8,178,203. Turning the fast path off saved 0.61 of 8.42 conditional
  MPKI, about 7%, on the old RTL (PERF-005.md:61-63); it is not
  measured on the current tree (PERF-005.md 6.1). The 44% is where
  mispredicts land, not what the fast path costs.
- Make it a compile switch in twin2. twin2 with it against twin2
  without it measures the fast path's cost inside the CBP framework,
  which also bears on PF-5 (the fast-path default).
- Unbounded capacity, one 3-bit counter per branch, is the right model:
  it matches the twin's other idealizations and leaves evictions in the
  FTB-miss step. The counter alone is not enough. twin2 must also
  reproduce the trust rule (ftb_confidence_override_rules.md: when the
  fast path decides and when it defers to TAGE), how the counter
  trains, and whether TAGE and SC still train on a branch the fast
  path decided. The task should name the documents that set each.

### 10.2 What "front end" still contains

Agreed: the decomposition should list the parts, not call the step one
thing. Sections 3.1 and 4 named most of them. With 1P and 2P in place,
pac_RTL_xP - pac_SW_xP contains:

- the FTB's misses (capacity, and branches not yet inserted);
- training at resolve (late updates);
- the pipelined history;
- updates lost in the FTQ scheduler (S5 drops LOW updates past
  capacity; R1 and R8 in PERF-006). These are updates that never
  happen, not late ones.

The per-slot split is no longer in this step: pac_SW_2P models it,
and pac_SW_1P - pac_SW_2P measures it.

Optional, for the task to decide: training at resolve can be modeled
in twin2 as a fixed update delay, and the pipelined history as a
delayed history update. Each as a compile switch gives one more
measured step.

### 10.3 Question 3

Agreed: the PA answers it, and names the documents in the task:
bp_cluster's p2 and p3 selection, and the SC, fast-path and loop
decision documents.

### 10.4 The decomposition, as now planned

50Perc conditional MPKI, mean of the 105 traces, each with its N:

```
  CBP entries (TAGE192, cbp2016, koizumi, ...)  reference points
  pac_SW_TAGE   pacino TAGE alone, 1P           pac_SW_TAGE - pac_SW_1P:
                                                what SC, loop and fast
                                                path add
  pac_SW_1P     pacino TAGE+SC+loop+fast, 1P    against the entries:
                                                pacino's design
  pac_SW_2P     the same, 2P, slot by rule A    pac_SW_2P - pac_SW_1P:
                                                the cost of two slots
  pac_RTL_1P    RTL, NUM_PRED_SLOTS=1           pac_RTL_1P - pac_SW_1P:
  pac_RTL_2P    RTL as built                    the front end (10.2);
                                                same for 2P
```

The fast-path switch of 10.1 adds pac_SW_xP with the fast path off.

## 11. Changed in the reference since this plan was written

The jimenez rows of perf/cbp2025_rv_rerun.csv were cai's results: the
submodule's jimenez/sources.mk built cai's sources. Fixed on the
submodule's jeff/baseline branch and rerun on the 105 traces; jimenez
is now 3.3624 (was 3.4396), 0.99 of TAGE192. Details in
misc/cbp_entries.md sections 4 and 5. PF-1 and PF-10's reference
standings should say so.
