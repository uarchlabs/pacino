// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Jeff Nye, uarchlabs.com
// SPDX-FileCopyrightText: 2026 Jeff Nye <jeff@uarchlabs.com>
//
// pac_twin.h -- THE PACINO SOFTWARE TWIN (PERF-005 Phase 4; restructured
// by PERF-007). One source for every twin; the switches are pac_cfg.h's.
// The update is IMMEDIATE in every mode: each conditional updates right
// after its own prediction (spec_update), so no prediction reads a state
// older than the last branch's update.
//
// THE PERF-005 MODE (PAC_TWIN_P005 1): pacino's TAGE alone, the branch's
// own PC, one history bit per branch in program order (a conditional's
// outcome, 1 for any other branch), the aging step per conditional.
//
// THE BLOCK MODE (PAC_TWIN_P005 0), PERF-007 Phase 2:
//   the blocks     pac_block.h: the ideal FTB and the walk, B1-B7
//   the PC         every predictor indexes with the BLOCK START: TAGE
//                  (bp_cluster.sv:1882, tage_pred_inp_p0[s].pc =
//                  ftq_pred_pc_p0; tage_table_hash_rules.md 30-33), SC
//                  (pac_sc.h), the loop predictor (pac_loop.h), the fast
//                  path's field (pac_fast.h)
//   the history    the bundle of each closed block (B7): one GHR bit per
//                  branch up to the first taken one, its resolved
//                  direction (a jump 1), slot 0 first, and the PHR bit
//                  pc[2] ^ pc[3] of the branch PC; a block with no branch
//                  writes nothing (bp_history_decisions.md 3.1 :146-147)
//   the aging      one TAGE lookup per block (bp_cluster.sv:681: TAGE is
//                  requested for every block), so one tick() per block,
//                  after the block's prediction and update
//   the slots      copy s of TAGE, SC and the loop predictor predicts and
//                  trains slot s (pacino_features.md 2.9; sc_decisions.md
//                  6; loop_pred_interfaces.md 61-63)
//
// THE FINAL DIRECTION (Phase 3), a conditional's, in rank order
// (fe_decisions.md 3.3 :419-426; bp_cluster.md :28-37;
// ftb_confidence_override_rules.md 4.3 :154-164; bp_cluster.sv:1098-1104,
// and r_lp_use_p3 / r_fp_use_p3 at p3):
//   1. a trusted loop prediction (PAC_TWIN_LOOP)
//   2. the fast path: a saturated conf field and ftb_fastpath_en
//      (PAC_TWIN_FAST)
//   3. SC's final direction, which keeps TAGE's in the two corners when
//      the chooser says so (PAC_TWIN_SC)
//   4. TAGE
// The FTB direction alone (conf MSB) is never the answer: TAGE answers
// every block in the twin.
// Every component predicts and trains on every conditional, whoever
// decided it (ftb_confidence_override_rules.md 3.3, 6; ftq_resolve.sv:564-
// 566). The conf fields train whether or not the fast path is enabled
// (ftb_confidence_override_rules.md 5 :181-182), so their count is the
// same in every build.
#ifndef PAC_TWIN_H
#define PAC_TWIN_H

#include <cstdint>
#include <cstdio>

#include "pac_block.h"
#include "pac_cfg.h"
#include "pac_fast.h"
#include "pac_loop.h"
#include "pac_sc.h"
#include "pac_tage.h"

class PacTwin {
 public:
  static const int SLOTS = PAC_TWIN_SLOTS;

  void setup(const char* name) {
    name_ = name;
    for (int s = 0; s < SLOTS; s++) {
      tage_[s].setup(PAC_TWIN_P005 != 0 || PAC_TWIN_DIAG_AGECOND != 0);
      sc_[s].setup();
      lp_[s].setup();
    }
#if !PAC_TWIN_P005
    walk_.listen([this](const pb::Block& b) { close(b); });
#endif
    long nt = PacTage::storage_bits() * SLOTS;
    long ns = PAC_TWIN_SC ? PacSc::storage_bits() * SLOTS : 0;
    long nl = PAC_TWIN_LOOP ? PacLoop::storage_bits() * SLOTS : 0;
    std::fprintf(stderr, "PACINO_TWIN %s slots %d sc %d loop %d fast %d "
                 "storage tage %ld sc %ld loop %ld total %ld bits\n", name_,
                 SLOTS, PAC_TWIN_SC, PAC_TWIN_LOOP, PAC_TWIN_FAST, nt, ns, nl,
                 nt + ns + nl);
  }

#if PAC_TWIN_P005
  void fetch(uint64_t) {}

  bool predict(uint64_t pc) { return tage_[0].predict(pc, gh_); }

  // spec_update: every branch, right after its prediction.
  void resolve(uint64_t pc, bool is_cond, bool dir, uint64_t) {
    if (is_cond) {
      tage_[0].update(pc, dir);
      gh_.push(dir);
    } else {
      gh_.push(true);
    }
  }

  void finish() {}
#else
  void fetch(uint64_t pc) { walk_.fetch(pc); }

  // A conditional: placed in its block (B3, B5), then predicted from the
  // block start by the copies of its slot.
  bool predict(uint64_t pc) {
    const pb::Br& b = walk_.branch(pc, pb::COND);
    Cur& c = cur_;
    c.pc = pc;
    c.start = walk_.start();
    c.slot = b.slot < 0 ? 0 : b.slot;
    c.tpc = PAC_TWIN_DIAG_BRPC ? pc : c.start;
    c.tage = tage_[c.slot].predict(c.tpc, gh_);
    c.dir = c.tage;
    c.src = SRC_TAGE;
#if PAC_TWIN_SC
    c.sc = sc_[c.slot].predict(c.start, c.tage, tage_[c.slot].post(), gh_,
                               phr_ & 1023);
    c.dir = c.sc;
    if (c.sc != c.tage) c.src = SRC_SC;
#endif
    bool fdir = false;
    c.key = PacFast::key(c.start, c.slot);
    bool fires = fast_.fires(c.key, fdir);
#if PAC_TWIN_FAST
    if (fires) { c.dir = fdir; c.src = SRC_FAST; }
#else
    (void)fires;
#endif
#if PAC_TWIN_LOOP
    c.lp = lp_[c.slot].predict(c.start);
    if (lp_[c.slot].is_loop()) { c.dir = c.lp; c.src = SRC_LOOP; }
#endif
    conds_++;
    return c.dir;
  }

  // spec_update: a conditional trains its copies and its conf field, then
  // the walk takes its direction; any other branch is placed and resolved
  // taken (B6).
  void resolve(uint64_t pc, bool is_cond, bool dir, uint64_t next_pc) {
    if (is_cond) {
      Cur& c = cur_;
      if (pc == c.pc) {
        tage_[c.slot].update(c.tpc, dir);
#if PAC_TWIN_SC
        sc_[c.slot].update(dir, pc, next_pc);
#endif
#if PAC_TWIN_LOOP
        lp_[c.slot].update(dir, pc, next_pc);
#endif
        fast_.update(c.key, dir);
        dec_[c.src]++;
        if (c.dir != dir) mis_[c.src]++;
      }
      c.pc = ~0ull;
    } else {
      walk_.branch(pc, pb::JUMP);
    }
    walk_.resolve(pc, is_cond ? dir : true, next_pc);
  }

  void finish() {
    std::fprintf(stderr, "PACINO_TWIN %s blocks %llu taken %llu split %llu "
                 "fall %llu trap %llu slot_mismatch %llu ftb_entries %zu "
                 "conds %llu fast_keys %zu fast_bits %zu\n", name_,
                 (unsigned long long)walk_.blocks(),
                 (unsigned long long)walk_.count(pb::TAKEN),
                 (unsigned long long)walk_.count(pb::SPLIT),
                 (unsigned long long)walk_.count(pb::FALL),
                 (unsigned long long)walk_.count(pb::TRAP),
                 (unsigned long long)walk_.mismatches(), walk_.ftb().size(),
                 (unsigned long long)conds_, fast_.keys(),
                 fast_.keys() * PacFast::CONF_BITS);
    std::fprintf(stderr, "PACINO_TWIN %s decided tage %llu sc %llu fast %llu "
                 "loop %llu mispred tage %llu sc %llu fast %llu loop %llu "
                 "lp_alloc %llu lp_blocked %llu\n", name_,
                 dec_[SRC_TAGE], dec_[SRC_SC], dec_[SRC_FAST], dec_[SRC_LOOP],
                 mis_[SRC_TAGE], mis_[SRC_SC], mis_[SRC_FAST], mis_[SRC_LOOP],
                 lp_[0].allocs(), lp_[0].blocked());
    for (int i = 0; i < walk_.ndisc(); i++)
      std::fprintf(stderr, "PACINO_TWIN %s trap instr %llu expected %#llx "
                   "fetched %#llx\n", name_,
                   (unsigned long long)walk_.disc(i).n,
                   (unsigned long long)walk_.disc(i).expect,
                   (unsigned long long)walk_.disc(i).pc);
  }
#endif

 private:
#if !PAC_TWIN_P005
  // A closed block: its history bundle (B7) and one aging step per copy.
  void close(const pb::Block& b) {
    for (int i = 0; i < b.n; i++) {
      gh_.push(b.br[i].taken);
      phr_ = (phr_ << 1) | uint32_t(((b.br[i].pc >> 2) ^ (b.br[i].pc >> 3))
                                    & 1);
    }
    if (!PAC_TWIN_DIAG_AGECOND)
      for (int s = 0; s < SLOTS; s++) tage_[s].tick();
  }
  // Who decided a conditional: TAGE (SC agreed or SC off), SC (it changed
  // TAGE's direction), the fast path, the loop predictor.
  enum { SRC_TAGE = 0, SRC_SC = 1, SRC_FAST = 2, SRC_LOOP = 3, NSRC = 4 };
  struct Cur {
    uint64_t pc = ~0ull, start = 0, tpc = 0, key = 0;
    int slot = 0, src = SRC_TAGE;
    bool tage = false, sc = false, lp = false, dir = false;
  };
  pb::Walk<SLOTS> walk_;
  Cur cur_;
  PacFast fast_;
  uint32_t phr_ = 0;               // bp_history PHR, bit 0 the newest
  unsigned long long conds_ = 0, dec_[NSRC] = {}, mis_[NSRC] = {};
#endif
  const char* name_ = "";
  PacTage tage_[SLOTS];
  PacSc sc_[SLOTS];
  PacLoop lp_[SLOTS];
  tg::Gh gh_;
};

#endif  // PAC_TWIN_H
