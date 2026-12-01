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
//   the slots      copy s of TAGE, SC's tables and the loop predictor
//                  predicts and trains slot s (pacino_features.md 2.9
//                  :381-384, "copy s is trained only by slot s's update
//                  channel"; sc_decisions.md 6 :195-197;
//                  loop_pred_interfaces.md 65-74, the banks diverge only
//                  by their slot's updates). SC's control state is one
//                  copy for every slot (pac_sc.h, sc_decisions.md 8)
//
// THE SECOND SLOT (BP-155, pac_SW_2P; PAC_TWIN_SLOTS 2), the rules as the
// PA read them, each confirmed here:
//   S1  a conditional's slot is its position among the branches of its
//       block from the block start, slot 0 the first (pac_block.h B3, B5;
//       fe_decisions.md 10 :671-674, "slot 0 is the block's first branch
//       field, slot 1 the second"). So one branch falls in slot 0 from one
//       block start and slot 1 from another.
//   S2  every slot's copy is indexed by the BLOCK START, not the branch
//       PC: TAGE (bp_cluster.sv:1882, every slot's tage_pred_inp_p0.pc =
//       ftq_pred_pc_p0), the loop predictor (bp_cluster.sv:1891;
//       loop_pred_interfaces.md 65-74), SC (bp_cluster.sv:1931), the fast
//       path's field (start, slot)
//   S3  SC's ST0-ST3 index bit 0 is the slot's OWN TAGE direction (R5,
//       sc_table_hash_rules.md 87-98; sc.sv:334-337): c.tage of the
//       slot's copy
//   S4  both slots of a block are predicted from the history at the
//       block's start: the bundle is written when the block closes, slot
//       0 first (bp_history_decisions.md 3.1 :152-157, 3.2 :166-176, 3.3
//       :210-214), so a slot-1 prediction never sees slot 0's bit
//   S5  every copy of TAGE takes one lookup per block, whether or not
//       its slot holds a branch: the cluster requests every slot for
//       every block (bp_cluster.sv:681, w_tage_pred_val_p0 =
//       {NUM_PRED_SLOTS{w_req_val_p0}}), and each slot's aging counter
//       steps on its own pred_rdy_p2 (tage_cntrl.sv:405-418); so close()
//       ticks every copy
//   S6  TAGE's use_alt_on_na counter and epoch are per slot (tage_cntrl.sv
//       :195, 201-204), inside each PacTage
// The update stays immediate: slot 0's update lands before slot 1's
// prediction of the same block, in SC's shared control state only (the
// other copies are the slot's own). The RTL predicts both slots in one
// cycle and trains at resolve; that difference is the front end's.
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
#include <unordered_map>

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
    sc_ctl_.setup();
    for (int s = 0; s < SLOTS; s++) {
      tage_[s].setup(PAC_TWIN_P005 != 0 || PAC_TWIN_DIAG_AGECOND != 0);
      sc_[s].setup(&sc_ctl_);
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
    c.pushes = pushes_;
    npred_[c.slot]++;
    conds_++;
    slot_conds_[c.slot]++;
    Ms& ms = slots_of_[pc];
    ms.mask |= uint8_t(1u << c.slot);
    ms.n++;
    return c.dir;
  }

  // THE COPY-SELECTION TEST'S VIEW (BP-155, slot_test.cc): the last
  // conditional's slot, block start and the history writes (bits pushed
  // into the GHR) seen at its prediction; the predictions and updates
  // each slot's copies have taken; the SC control state copy s reads.
  int last_slot() const { return cur_.slot; }
  const PacScCtl& sc_ctl(int s) const { return sc_[s].ctl(); }
  uint64_t last_start() const { return cur_.start; }
  unsigned long long last_pushes() const { return cur_.pushes; }
  unsigned long long pushes() const { return pushes_; }
  unsigned long long npred(int s) const { return npred_[s]; }
  unsigned long long nupd(int s) const { return nupd_[s]; }
  unsigned long long slot_mask(uint64_t pc) const {
    auto it = slots_of_.find(pc);
    return it == slots_of_.end() ? 0 : it->second.mask;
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
        nupd_[c.slot]++;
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
                 lp_allocs(), lp_blocked());
    // THE BRANCHES IN MORE THAN ONE SLOT (BP-155): conditional PCs
    // predicted in slot 0 from one block start and in slot 1 from another
    // (S1), and the conditionals they make.
    unsigned long long pcs = 0, multi_pcs = 0, multi_conds = 0;
    for (const auto& kv : slots_of_) {
      pcs++;
      if (kv.second.mask == 3) { multi_pcs++; multi_conds += kv.second.n; }
    }
    std::fprintf(stderr, "PACINO_TWIN %s slot_conds s0 %llu s1 %llu "
                 "cond_pcs %llu multi_slot_pcs %llu multi_slot_conds %llu\n",
                 name_, slot_conds_[0],
                 SLOTS > 1 ? slot_conds_[SLOTS - 1] : 0ull,
                 pcs, multi_pcs, multi_conds);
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
      pushes_++;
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
    unsigned long long pushes = 0;
    int slot = 0, src = SRC_TAGE;
    bool tage = false, sc = false, lp = false, dir = false;
  };
  // The slots a conditional PC was predicted in (bit s), and its count.
  struct Ms {
    uint8_t mask = 0;
    unsigned long long n = 0;
  };
  unsigned long long lp_allocs() const {
    unsigned long long n = 0;
    for (int s = 0; s < SLOTS; s++) n += lp_[s].allocs();
    return n;
  }
  unsigned long long lp_blocked() const {
    unsigned long long n = 0;
    for (int s = 0; s < SLOTS; s++) n += lp_[s].blocked();
    return n;
  }
  pb::Walk<SLOTS> walk_;
  Cur cur_;
  PacFast fast_;
  uint32_t phr_ = 0;               // bp_history PHR, bit 0 the newest
  unsigned long long conds_ = 0, dec_[NSRC] = {}, mis_[NSRC] = {};
  unsigned long long pushes_ = 0, npred_[SLOTS] = {}, nupd_[SLOTS] = {};
  unsigned long long slot_conds_[SLOTS] = {};
  std::unordered_map<uint64_t, Ms> slots_of_;
#endif
  const char* name_ = "";
  PacTage tage_[SLOTS];
  PacScCtl sc_ctl_;                // SC's control state, every slot's
  PacSc sc_[SLOTS];
  PacLoop lp_[SLOTS];
  tg::Gh gh_;
};

#endif  // PAC_TWIN_H
