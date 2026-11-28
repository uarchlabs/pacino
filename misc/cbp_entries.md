# CBP2025 entries: conditional predictor parameters

Sections 1-4 are read from the source in tools/cbp2025/entries/ (read
only; nothing built or run). Section 5 records the jimenez fix made
afterward. Written in session-088, after PERF-006, for the PA beside
twin_plan.md. Paths below are relative to tools/cbp2025/entries/. "H"
is an entry's cbp2016_tage_sc_l.h.

Storage figures marked (c) are computed by evaluating the entry's own
size-counting code with its defines, not taken from a printed run.

## 1. Summary table

| entry | design | tagged TAGE | bimodal | SC | loop | other parts | storage |
|---|---|---|---|---|---|---|---|
| cbp2016 | TAGE-SC-L, the CBP2016 winner | NHIST 36 slots, 18 lengths 6-3000; 10 + 20 banks of 2^10; tags 8/12 b | 2^13 | bias 3 x 2^8; global {40,24,10}; path {25,16,9}; 3 local groups (256/16/16 histories); IMLI; 6 b counters | 32 entries | none | 523,355 b, ~64 KB (c) |
| tage192 | the cbp2016 code at 192 KB | same lengths; 10 + 20 banks of 2^11; tags 10/14 b | 2^18 | same groups, tables 2-8x larger; local histories 512/32/32 | 256 | none | 1,549,847 b, ~189 KB (c) |
| behrendt | TAGE-SC-L + local and global perceptrons | lengths 4-3000; banks of 2^11; tags 10/14 b; NNN 2 | 2^17 | global group of 4 tables {40,24,10,5} | 64 | local-history perceptron (32 branches, 124 b history); global perceptron (16 branches, 128 b history); hard-branch table 64 x 8 | ~187 KB (c) |
| cai | TAGE-SC-L + correlation predictor, chosen by a Bloom filter | NHIST 42, 21 lengths 6-3000; 5 banks of 2^10 + 18 banks of 2^12; tags 8/12 b; no 2-way region | 2^15 | 8 b counters; LOGBIAS 9, LOGLNB 11 | 32 | correlation predictor on 6 features (call depth, recent indirects, recent far branches); Bloom filter 174,745 b | TAGE-SC-L ~169 KB (c) + Bloom ~21 KB + correlation tables (std::map, unbounded) |
| fan | cbp2016 unchanged + "BALL" value-based predictor | as cbp2016 | 2^13 | as cbp2016 | 32 | predicts from predicted load and ALU values: data cache 128 x 11 x 64 B; load and ALU pattern tables 512 each; branch chain table 256 sets; E-VTAGE | 186.6 KB (author's figure) |
| jimenez | cbp2016 TAGE-SC-L + multiperspective perceptron (MPP) + combiner | as cbp2016 | 2^13 | as cbp2016, plus a counter transfer table | 32 | MPP, 33 features, 6 b weights sized to fill 192 KB; 2 Bloom filters, 24 KB; combiner with 24 slope/bias pairs | 192 KB (fixed by the code). Built as cai until the fix of section 5 |
| man | modified TAGE-SC-L + load-value correlated predictor | lengths 6-3000; 9 + 21 banks of 2^11; tags 11/14 b | 2^17 | reworked: per-set local, local, IMLI-OH, forward and backward path; 7 b counters | 64 | hard-branch table 128 entries; correlation tables 16 x 128 sets x 2 ways keyed by load PC and value | TAGE-SC-L ~173 KB (c) + ~14 KB; rest depends on runtime cache parameters |
| mose | larger TAGE-SC-L + perceptron + arbiter + idiom tracker | NHIST 48, 24 lengths 9-4908; 15 + 33 banks of 2^10; u 2 b | 2^17 | 7 b counters; LOGBIAS 11 | 32 | perceptron, 11 features; arbiter 8 buckets; idiom tracker (for-loops, asciz) | TAGE-SC-L ~128 KB (c); total set at run time, not computed. All 105 rerun rows Fail |
| ros | reworked TAGE-SC-L | 21 tables, lengths 2-3157; 14 + 30 banks of 2^11; tags 9/12 b | 2^16 | 3 local groups (512/64/32 histories); IMLI; 6 b counters | 64, 4-way | none | ~191.6 KB (c) |
| seznec | TAGE-SC, no loop predictor | 28 tables, 2-way, 28 banks of 1024 sets; tags 14 b; u 2 b; lengths 3-1000 branches | 2^15 | 5 global groups; 4 local groups (L, S, T, Q); 4 IMLI tables | compiled out | none | ~191.4 KB (c) |
| koizumi (RUNLTS) | TAGE-SC using register values | 23 tables, lengths 6-4316 history bits; 9 + 25 banks of 2^11; tags 9/13 b | 2^17 | 3 local groups; call-stack group; IMLI; bias tables chosen by register values; TAGE/SC chooser | none | register-value tracking, 65 registers | ~191.75 KB (c) |
| pacino, one slot | TAGE + SC + loop | T0 + T1-T4, 2048 x 16 b each | (T0) | ST0-ST3 + ST4 (BrIMLI); no local history | 256 | none | 20.88 KB (TAGE 16.50, SC 2.25, loop 2.13) |

Copies of other entries:

- exp_seznec: sources.mk:1 sets ENTRY=seznec, so it builds seznec's
  files. Its own header differs from seznec's only in comments.
- exp_koizumi: koizumi plus one debug print (my_cond_branch_predictor.cc
  :1605). Same predictions.
- hist1: not a contest entry (nhist1.hpp:3-4, README.md:1). A split of
  koizumi into several files, same parameters.

## 2. Citations

### cbp2016 (cbp2016/cbp2016_tage_sc_l.h)

- Defines on: SC, IMLI, LOCALH, LOOPPREDICTOR, LOCALS, LOCALT (H:28-35).
  PRINTSIZE off (H:26).
- NHIST 36 (H:192); NBANKLOW 10, NBANKHIGH 20 (H:194-195); BORN 13
  (H:200); 2-way for tables 9-22 (H:203-204); MINHIST 6, MAXHIST 3000
  (H:208-209); LOGG 10, TBITS 8 (+4 high) (H:212-213, 552); NNN 1
  (H:220); LOGB 13, HYSTSHIFT 2 (H:221-222); PHISTWIDTH 27, UWIDTH 1,
  CWIDTH 3 (H:225-227). NOSKIP leaves 21 of 36 tables active
  (H:533-541).
- Loop: LOGL 5, 10 b iteration count, 10 b tag (H:17-19).
- SC: PERCWIDTH 6 (H:42); LOGBIAS 8 (H:45); IMLI (H:54-64); global
  (H:72-74); path (H:80-82); local 1 (H:88-95); local 2 (H:98-105);
  local 3 (H:108-114); thresholds (H:121-149).
- Size code H:345-441. It counts the loop bits twice (H:366-372); the
  figure above leaves the second count out.

### tage192 (tage192/cbp2016_tage_sc_l_192kb.h)

Included at tage192/my_cond_branch_predictor.h:21. Defines that differ
from cbp2016, by line in the 192 KB header:

| define | cbp2016 | tage192 | line |
|---|---|---|---|
| PRINTSIZE | off | on | 26 |
| LOGL | 5 | 8 | 17 |
| LOGBIAS | 8 | 11 | 45 |
| LOGINB | 8 | 10 | 54 |
| LOGIMNB | 9 | 11 | 61 |
| LOGGNB | 10 | 12 | 72 |
| LOGPNB | 9 | 11 | 81 |
| LOGLNB | 10 | 11 | 88 |
| LOGLOCAL | 8 | 9 | 94 |
| LOGSNB | 9 | 10 | 98 |
| LOGSECLOCAL | 4 | 5 | 104 |
| NTLOCAL | 16 | 32 (LOGTLOCAL 5) | 114-115 |
| LOGG | 10 | 11 | 213 |
| TBITS | 8 | 10 | 214 |
| LOGB | 13 | 18 | 223 |

NHIST, the history lengths, bank counts, BORN, counter widths and all
SC history lists are unchanged.

### behrendt

- Final prediction order: my_cond_branch_predictor.h:119-145. TAGE
  update skipped where a perceptron wins: my_cond:221-226, H:1249-1254.
- H changes: LOGL 6 (16), LOOPTAG 12 (18), LOGBIAS 9 (44), LOGIMNB 10
  (60), LOGGNB 11 (71), GNB 4 (72-73), LOGLNB 11 (87), LOGLOCAL 9 (93),
  LOGSNB 10 (97), MINHIST 4 (207), LOGG 11 (211), TBITS 10 (212), NNN 2
  (219), LOGB 17 (221).
- H2P table: H2P_identification.h:11-24. Local perceptron:
  local_hist_perceptron.h:13-64. Global perceptron:
  global_hist_perceptron.h:12-24. Size printed by terminate(),
  my_cond:68-86.

### cai

- Choice by Bloom filter: cond_branch_predictor_interface.cc:188-201;
  insertion on mispredict: cc:441-450; TAGE trained only for filtered
  PCs: cc:457-464.
- Parameters in knobs.h: defines on (23-31); PERCWIDTH 8 (35); LOGBIAS
  9 (38); LOGLNB 11 (54); NHIST 42 (89); NBANKLOW 5, NBANKHIGH 18, BORN
  7 (91-93); BORNINFASSOC 43, BORNSUPASSOC 42 (95-96); LOGG_LOW 10,
  LOGG_HIGH 12, TBITS 8 (105-107); LOGB 15 (111); Bloom size and hashes
  (6-7); correlation tag and weight widths (4-9).
- Correlation tables are std::map (correlation.h:54-59, 146, 167).

### fan

- Uses the unchanged cbp2016 header (interface.cc:23). Final
  prediction: interface.cc:85-88; override condition:
  my_cond_branch_predictor.h:2442-2450.
- Components: my_cond_branch_predictor.h:116-122, 185, 257, 299-321,
  450-464, 546-550, 595-599, 848-935. Storage comment: .h:85-95.

### jimenez

- TAGE-SC-L then MPP: interface.cc:60-61. Combiner: mpp/combine.h:8-28,
  242-266. Bloom filters: combine.h:30-36, 230-231. Budget fixed at
  192 KB: combine.h:223, 313-319. MPP features:
  my_cond_branch_predictor.h:69-103; table sizes set at run time:
  mpp/mpp.h:547-596.
- H: no define changes; counter transfer table added (H:36-50).

### man

- Header has no #ifdef switches (H:22-216). Final prediction:
  interface.cc:63-66; my_cond_branch_predictor.cc:133-203.
- TAGE: NHIST 36 (H:180); banks 9 + 21, BORN 13 (H:182-191); LOGG 11,
  TBITS 11 (+3) (H:198-199, 475); LOGB 17 (H:205). Loop: LOGL 6, 14 b
  count, 20 b tag (H:25-27). SC: PERCWIDTH 7 (H:33) and components
  H:37-109.
- Hard-branch table: my_cond_branch_predictor.h:131-138, 239.
  Correlation tables: .h:28, 318-322, 640. Size printers: H:330-365,
  .h:731-755; cache sizes are runtime externs (lib/parameters.h:55-57).

### mose

- Idiom tracker overrides when it predicts: interface.cc:91-100; on by
  default (Makefile:51, interface.cc:28-31). Perceptron and arbiter:
  my_cond_branch_predictor.h:100-101, 159-171.
- H changes: WIDTHNBITERLOOP 12 (18), LOOPTAG 11 (19), PERCWIDTH 7 (42),
  LOGBIAS 11 (45), NHIST 48 (192), NBANKLOW 15 (194), NBANKHIGH 33
  (195), BORN 11 (200), BORNINFASSOC 8, BORNSUPASSOC 17 (203-204),
  MINHIST 9, MAXHIST 4908 (208-209), NNN 2 (220), LOGB 17 (222),
  PHISTWIDTH 25 (225), UWIDTH 2 (226).
- Perceptron: idioms/perceptron.h:918-983; size by GET_SIZE
  (perceptron.h:1179-1197).

### ros (ros/tage_sc_l.h)

- Defines on: LOOPPREDICTOR, SC, IMLI, LOCALH/S/T (34-43).
- TAGE: NHIST 42 with odd slots unused (Utils.h:128; 419-421); BORN 9
  (Utils.h:129); NBANKLOW 14, NBANKHIGH 30 (157-158); NNN 2 (165);
  PHISTWIDTH 27, LOGG 11, tags 9/12, CWIDTH 3, UWIDTH 1 (167-173);
  history formula 392-405. Bimodal: Bimodal.h:67-68.
- Loop: LoopPredictor.h:136-141. SC: 51-144. Size: 204-294 (counts the
  loop bits twice at 224, 231).

### seznec (seznec/my_cond_branch_predictor.h)

- LOGSCALE 4, LOGT 11, LOGB 15 (35-37); MINHIST 3, MAXHIST 1000
  (40-41); loop parameters present but LOOPPREDICTOR off (46-48, 117);
  NHIST 28, NBANK 28, TBITS 14 (51-53); UWIDTH 2, LOGASSOC 1 (56-57);
  LOGG 10 (60); CWIDTH 3 (427).
- SC: PERCWIDTH 6 (123); bias 146-183; global groups 236-266; local
  groups 192-229; thresholds 275-298. Final choice: 1431-1433.
- Size: predictorsize(), 540-674 (PRINTSIZE on at 33).

### koizumi (koizumi/my_cond_branch_predictor.cc)

- NHIST 23, MINHIST 6, rate 1.19 (144-147); banks 9 + 25 (626-631);
  LOGG 11 (633); tags 9/13 (634, 921); LOGB 17 (637-641); CWIDTH 3,
  UWIDTH 1, PHISTWIDTH 27 (643-645).
- SC: bias 217-311; GEHL groups 451-485; IMLI 313-337; register bias
  21-28, 78-80, 134-140. Chooser 851-874, 1256-1268.
- Size: print_predictorsize(), 759-822. Line 784 uses = where += is
  meant, dropping 12 bits.

### pacino

- pacino_features.md 2.9 (per-slot sizes); sc_decisions.md 6 (SC
  tables). Two copies, one per prediction slot: 41.75 KB in all.

## 3. Findings

1. jimenez was built from cai's source. jimenez/sources.mk:1 set
   ENTRY=cai. cbp.jimenez and cbp.cai were byte-identical, and their
   rerun rows match on every trace. The jimenez rows of
   perf/cbp2025_rv_rerun.csv up to PERF-006 are cai's results.
   Assessment in section 4; the fix in section 5.
2. The stock size code (cbp2016 H:366-372, also ros) counts the loop
   predictor twice. A PRINTSIZE total from it is a little high. Any
   size-matched build (twin_plan.md 3.2) should check its count.
3. Every entry except cbp2016 (64 KB) uses close to the 192 KB limit,
   about 9x pacino's 20.88 KB per slot. Several also use inputs pacino's
   predictor does not have: register values (koizumi), load values
   (man, fan) and idiom tracking (mose).

## 4. Assessment: is ENTRY=cai in jimenez/sources.mk a mistake?

Yes. The evidence:

- The sources.mk files follow two patterns. Some name their own
  directory literally (behrendt, cai, exp_koizumi). Others set ENTRY to
  their own name and use $(ENTRY) (mose/sources.mk:1 ENTRY=mose).
  jimenez uses the second pattern but names another entry.
- The same file adds -Ientries/$(ENTRY)/mpp (jimenez/sources.mk:6).
  The mpp/ directory exists only under jimenez/ (it holds mpp.h,
  combine.h, branch.h, eval.h, hash.h); cai has no mpp/. That line was
  written for jimenez. With ENTRY=cai it names a directory that does
  not exist, which the compiler skips without a message.
- The submission archive zips/submission_53-Jimenez.zip contains
  Jimenez's own interface.cc, my_cond_branch_predictor.h, the modified
  cbp2016_tage_sc_l.h and the mpp/ files. Its Makefile builds those
  files (jimenez/Makefile:31-35). Nothing in the submission refers to
  cai.
- Effect in the top Makefile: line 45 includes each entry's sources.mk,
  and ENTRY_SRCS and ENTRY_INCS are set with :=, so they expand at once
  with ENTRY=cai. cbp.jimenez is then linked from
  entries/cai/cond_branch_predictor_interface.cc and
  entries/cai/my_cond_branch_predictor.cc, compiled with -Ientries/cai.
  The result is cai's predictor, which matches the identical binaries
  (sha 4eef4667) and identical rerun results.
- Exception: on the command line (make ENTRY=jimenez) a variable
  overrides the file's assignment, and line 23 limits the build to that
  entry. A build done that way would be correct. The default build of
  all entries, which is what produced the rerun binaries, is not.

The likely cause is a copy of a template sources.mk where the ENTRY
line was not renamed. exp_seznec/sources.mk:1 (ENTRY=seznec) may be
the same kind of slip, but its header differs from seznec's only in
comments, so its results do not change.

## 5. The fix

Made by Jeff on the submodule's jeff/baseline branch (session-088):

- entries/jimenez/sources.mk:1 changed from ENTRY=cai to ENTRY=jimenez.
  The file now names entries/jimenez sources and includes
  -Ientries/jimenez -Ientries/jimenez/mpp.
- cbp.jimenez rebuilt alone (make -B -C tools/cbp2025 ENTRY=jimenez).
  Its sha256 is now ee260c90 (cbp.cai stays 4eef4667). Jimenez's own
  code compiled without change.
- Found during the fix: the shared framework printed a debug line,
  "HERE <seq_no><piece> <pc> <next_pc> <predict_cycle>", on every
  branch misprediction (lib/uarchsim.cc:773). It is output only and
  changes no prediction or MPKI. Every binary built before the fix
  has it, so every runner log of the reruns up to PERF-006 contains
  it. The line is now commented out. Only cbp.jimenez has been
  rebuilt without it; the other ten binaries keep it until they are
  rebuilt (make -B -C tools/cbp2025 all), which changes their sha256
  but not their results.
- exp_seznec/sources.mk:1 (ENTRY=seznec) is not changed. exp_seznec is
  not built or run by tools/perf_rerun.py.

The rerun (2026-11-28):

- jimenez run on the 105 traces into a separate table:
  python3 tools/perf_rerun.py --plan full --only jimenez
  --out perf/cbp2025_rv_rerun_jimenez.csv
  --logs ../cbp_traces_rv/rerun_jimenez
- Checked with tools/perf_rerun_merge.py: 105 rows, all Pass, one
  binary (ee260c90); MispBr changed on 105 of 105 rows; 0 of the 5
  orig rows equal the golden results (expected, see below).
- Merged into perf/cbp2025_rv_rerun.csv. The table before the merge is
  kept as perf/cbp2025_rv_rerun.pre_jimenez.csv.
- 50Perc conditional MPKI, mean of 105: old (cai's) 3.4396, new
  3.3624. Against TAGE192 (3.3992) the ratio is 0.99. Order of the
  real CBP columns now: koizumi 3.1721, seznec 3.3357, man 3.3427,
  jimenez 3.3624, behrendt 3.3785, ros 3.3854, tage192 3.3992, cai
  3.4396, fan 3.5097, cbp2016 3.7124 (mose left out, all rows Fail).
- tools/perf_vs_tage.py no longer reports cai and jimenez as identical.

Still to do:

1. tools/cbp2025/golden_results/jimenez holds cai's results too; its
   orig rows will not equal the new run. Regenerate or annotate it on
   jeff/baseline.
2. For the PA: perf_decisions.md PF-1 should say that the jimenez
   figures before this fix are cai's, and name the binary sha of the
   new rows.
