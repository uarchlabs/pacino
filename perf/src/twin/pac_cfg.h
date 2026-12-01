// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Jeff Nye, uarchlabs.com
// SPDX-FileCopyrightText: 2026 Jeff Nye <jeff@uarchlabs.com>
//
// pac_cfg.h -- THE COMPILE SWITCHES OF THE PACINO SOFTWARE TWIN (PERF-007).
//
// One source (perf/src/twin) builds every twin; perf/Makefile twin builds
// each as its own CBP2025 entry under perf/build/twin_cbp and sets every
// switch on the compile line (TWIN_DEFS). The defaults below are
// pac_SW_1P.
//
//   PAC_TWIN_P005   1: THE PERF-005 MODE. The branch's own PC, one history
//                   bit per branch pushed at its spec_update (a
//                   conditional's outcome, 1 for any other branch), the
//                   TAGE aging step on every conditional prediction: the
//                   twin of PERF-005 Phase 4, kept to prove the restructure
//                   (PERF-007 Phase 1). Requires the three components off.
//                   0: the block mode (Phase 2): pacino's blocks, its
//                   per-block history bundle and its block-start PC.
//   PAC_TWIN_SC     1: pacino's statistical corrector (Phase 3).
//   PAC_TWIN_LOOP   1: pacino's loop predictor (Phase 3).
//   PAC_TWIN_FAST   1: the FTB fast path, ftb_fastpath_en = 1 (PF-5;
//                   Phase 3). 0: ftb_fastpath_en = 0.
//   PAC_TWIN_SLOTS  NUM_PRED_SLOTS, 1 or 2 (bp_defines_pkg BP_NUM_PRED_
//                   SLOTS). One copy of TAGE, SC and the loop predictor
//                   per slot. PERF-007 runs 1; PERF-008 runs 2.
// Two diagnostic switches of the block mode, for PERF-007 Phase 2's
// attribution of pac_SW_TAGE's step against PERF-005; 0 in every twin of
// the decomposition:
//   PAC_TWIN_DIAG_BRPC     1: TAGE indexes with the branch's own PC, not
//                          the block start
//   PAC_TWIN_DIAG_AGECOND  1: the TAGE aging interval steps once per
//                          conditional prediction, as PERF-005's did, not
//                          once per block
// With both at 1 the block mode differs from the PERF-005 mode only in its
// history (the per-block bundle), so a build with both reproduces
// perf005_twin.csv exactly when the bundle carries PERF-005's bits.
// The loop predictor's minimum trip count (PERF-007 Phase 3 proposed it;
// TD#224, accepted by Jeff, session-087; built in the RTL by BP-155 as
// bp_defines_pkg LP_MIN_ITR 1, loop_pred.sv's update):
//   PAC_TWIN_LP_MINITR     an exit at a trip count below it does not raise
//                          the loop entry's confidence (cnf set 0), so a
//                          branch whose exits are at count 0 is never a
//                          trusted loop. Default 1, matching the RTL. 0 is
//                          the rule before BP-155 (perf007_sw_1p.csv).
#ifndef PAC_CFG_H
#define PAC_CFG_H

#ifndef PAC_TWIN_LP_MINITR
#define PAC_TWIN_LP_MINITR 1
#endif

#ifndef PAC_TWIN_DIAG_BRPC
#define PAC_TWIN_DIAG_BRPC 0
#endif
#ifndef PAC_TWIN_DIAG_AGECOND
#define PAC_TWIN_DIAG_AGECOND 0
#endif

#ifndef PAC_TWIN_P005
#define PAC_TWIN_P005 0
#endif
#ifndef PAC_TWIN_SC
#define PAC_TWIN_SC 1
#endif
#ifndef PAC_TWIN_LOOP
#define PAC_TWIN_LOOP 1
#endif
#ifndef PAC_TWIN_FAST
#define PAC_TWIN_FAST 1
#endif
#ifndef PAC_TWIN_SLOTS
#define PAC_TWIN_SLOTS 1
#endif

#if PAC_TWIN_SLOTS != 1 && PAC_TWIN_SLOTS != 2
#error "PAC_TWIN_SLOTS is NUM_PRED_SLOTS: 1 or 2"
#endif
#if PAC_TWIN_P005 && (PAC_TWIN_SC || PAC_TWIN_LOOP || PAC_TWIN_FAST || \
                      PAC_TWIN_SLOTS != 1)
#error "the PERF-005 mode is TAGE alone at one slot"
#endif

#endif  // PAC_CFG_H
