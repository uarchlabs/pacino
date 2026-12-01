// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Jeff Nye, uarchlabs.com
// SPDX-FileCopyrightText: 2026 Jeff Nye <jeff@uarchlabs.com>
//
// pac_sc.h -- PACINO'S STATISTICAL CORRECTOR IN THE SOFTWARE TWIN (PERF-007
// Phase 3; the copies split by BP-155). The tables one copy per slot
// (PacSc), the control state one copy (PacScCtl); the rules, each cited
// where applied:
//   the tables     ST0-ST3 512 x 6b counters, ST4 (BrIMLI) 1024 x 6b
//                  (sc_decisions.md 6 :195-217; bp_defines_pkg.sv:464-476
//                  SC_TBL_ENTRIES, SC_TBL_IDX, SC_TBL_CTR), init 0
//                  (SC_SRAM_INIT_VALUE, :488); counters -32..31
//                  (SC_CTR_MIN/MAX, :493-494)
//   the PC         the staged BLOCK START (sc_table_hash_rules.md 56-63;
//                  bp_cluster.sv:1931, w_sc_inp_pc_p2 = r_pc_p2)
//   the ST0-ST3    index (sc_table_hash_rules.md 87-98, R5 accepted
//   index          session-087; sc.sv:334-337): {PC[8:1], TAGE direction}
//                  XOR the table's fold, 9 bits; ST0's fold 0; ST1-ST3
//                  fold SC_TBL_HIST 4, 16, 64 bits of the GHR into
//                  SC_TBL_FH 9 (bp_defines_pkg.sv:470-471, bp_history.sv:
//                  321-332), the canonical fold (bp_history_decisions.md 6)
//   the ST4 index  get_br_imli_idx, IDX_IMLI_PHR (sc_table_hash_rules.md
//                  131-171, sc_decisions.md 12 :709-740): pc = PC[15:6] of
//                  the block start, phr = the PHR's 10 newest bits
//                  (bp_history_decisions.md 3.2 :199-203), index pc ^
//                  (br_imli == 0 ? phr : br_imli) ^ (pc >> 4)
//   the prediction sc_decisions.md 9 :396-467 (sc_cntrl.sv:285-366): sum
//                  of 2 * ctr + 1 over the five tables plus tage_extd_ctr,
//                  10b signed; SC's own direction sum >= 0; the two
//                  corners (TAGE strong and |sum| < thr >> 1; TAGE medium
//                  and |sum| < thr >> 2) choose by their chooser
//   the update     sc_decisions.md 10 :494-571 (sc_cntrl.sv:373-520): the
//                  counters step toward the outcome when SC's own
//                  direction was wrong or |sum| < thr; TC and the
//                  threshold (SC_THRSH_MID 10, 1..512; TC 7b); the
//                  chooser of the corner consulted, on SC's own direction
//                  (R2, accepted session-087)
//   BrIMLI         sc_decisions.md 12 :621-672 (sc_cntrl.sv:504-518): a
//                  taken backward conditional; branch_range PC[15:6] of the
//                  BRANCH PC, backward when the target < the branch PC
//                  (ftq_upd_conv.sv:238-247)
//   who trains     every conditional, whoever decided it
//                  (ftb_confidence_override_rules.md 6; ftq_resolve.sv:
//                  565, upd_sc_val for every COND)
//   the copies     (BP-155) THE TABLES are per slot: "Each table contains
//                  two RAMs, one for each prediction slot ... no conflict
//                  or shared information between these RAMs"
//                  (sc_decisions.md 6 :195-197). THE CONTROL STATE is one
//                  copy, shared by the slots: threshold, TC, the two
//                  choosers, br_imli, bb_hist, last_back_pc are scalar
//                  registers (sc_decisions.md 8 :294-327; sc_cntrl.sv:31-
//                  39, 213), so PacScCtl is held once by the twin and
//                  passed to every slot's PacSc. Not in N: pacino_features
//                  .md 2.9 counts no control register. The RTL's rule for
//                  two updates in one cycle (the lowest-indexed slot drives
//                  the shared state, sc_cntrl.sv:33-39, 407-410) has no
//                  case in the twin, which updates one conditional at a
//                  time; the update it drops is the front end's.
#ifndef PAC_SC_H
#define PAC_SC_H

#include <cstdint>
#include <cstring>

#include "tage_hash.h"

// SC's control state (sc_decisions.md 8), one copy for every slot. Reset
// values as 8 :332-345.
struct PacScCtl {
  static const int THR_MID = 10;
  int thr = THR_MID, tc = 0, ch_hi = 0, ch_med = 0;
  uint32_t br_imli = 0, bb_hist = 0, lbp = 0;
  void setup() { *this = PacScCtl{}; }
};

class PacSc {
 public:
  static const int NT = 5;
  static constexpr int ENT[NT] = {512, 512, 512, 512, 1024};
  static constexpr int IDX[NT] = {9, 9, 9, 9, 10};
  static constexpr int HIST[NT] = {0, 4, 16, 64, 0};
  static const int FH = 9;                       // SC_TBL_FH[1:3]
  static const int CTR_BITS = 6;
  static const int CTR_MAX = 31, CTR_MIN = -32;
  static const int LSUM_BITS = 10;
  static const int THR_MIN = 1, THR_MID = PacScCtl::THR_MID, THR_MAX = 512;
  static const int TC_MAX = 63, TC_MIN = -64;    // SC_TC_BITS 7
  static const int CH_MAX = 31, CH_MIN = -32;    // SC_CHOOSER_BITS 6
  enum { CH_NONE = 0, CH_MED = 1, CH_HIGH = 2 };

  static long storage_bits() {
    long b = 0;
    for (int t = 0; t < NT; t++) b += long(ENT[t]) * CTR_BITS;
    return b;
  }

  // This slot's tables, and the control state it reads and trains (one
  // copy for every slot, held by the caller).
  void setup(PacScCtl* ctl) {
    std::memset(t_, 0, sizeof(t_));
    c_ = ctl;
  }

  // The prediction of a block's slot: start the block start, tk and post
  // TAGE's direction and post-mux provider counter (3b).
  bool predict(uint64_t start, bool tk, int post, const tg::Gh& gh,
               uint32_t phr10) {
    M& m = m_;
    const PacScCtl& c = *c_;
    uint32_t base = uint32_t(start & 0x1fe) | (tk ? 1u : 0u);
    for (int t = 0; t < 4; t++) {
      uint32_t f = t ? gh.fold(HIST[t], FH) : 0;
      m.idx[t] = (base ^ f) & uint32_t(ENT[t] - 1);
    }
    uint32_t bpc = uint32_t(start >> 6) & 1023;
    uint32_t fi = c.br_imli == 0 ? (phr10 & 1023) : c.br_imli;
    m.idx[4] = (bpc ^ fi ^ (bpc >> 4)) & uint32_t(ENT[4] - 1);
    int sum = 0;
    for (int t = 0; t < NT; t++) {
      m.ctr[t] = t_[t][m.idx[t]];
      sum += 2 * m.ctr[t] + 1;
    }
    sum += 2 * post - 7;                         // tage_extd_ctr
    sum = wrap(sum);                             // 10b signed, never hit
    m.abs = sum < 0 ? -sum : sum;
    m.lcl = sum >= 0;
    m.tage = tk;
    bool strong = post == 0 || post == 7;
    bool weak = post == 3 || post == 4;
    bool medium = !strong && !weak;
    bool vlo = m.abs < (c.thr >> 1), vvlo = m.abs < (c.thr >> 2);
    m.ch = CH_NONE;
    if (m.lcl == tk) {
      m.fin = m.lcl;
    } else if (strong && vlo) {                  // corner 1
      m.fin = c.ch_hi >= 0 ? m.lcl : tk;
      m.ch = CH_HIGH;
    } else if (medium && vvlo) {                 // corner 2
      m.fin = c.ch_med >= 0 ? m.lcl : tk;
      m.ch = CH_MED;
    } else {
      m.fin = m.lcl;                             // the general case: SC
    }
    return m.fin;
  }

  bool lcl() const { return m_.lcl; }
  // The control state this copy reads and trains (slot_test.cc).
  const PacScCtl& ctl() const { return *c_; }

  // The immediate update of the last prediction: res the outcome, pc the
  // branch PC, target the resolved taken target. This slot's counters,
  // then the shared control state.
  void update(bool res, uint64_t pc, uint64_t target) {
    const M& m = m_;
    PacScCtl& c = *c_;
    bool wrong = m.lcl != res;
    bool lo = m.abs < c.thr;
    if (wrong || lo)
      for (int t = 0; t < NT; t++)
        t_[t][m.idx[t]] = int8_t(sat(m.ctr[t], res ? 1 : -1, CTR_MIN,
                                     CTR_MAX));
    int tci = wrong ? sat(c.tc, 1, TC_MIN, TC_MAX)
                    : lo ? sat(c.tc, -1, TC_MIN, TC_MAX) : c.tc;
    if (tci == TC_MAX) { c.tc = 0; c.thr = sat(c.thr, 1, THR_MIN, THR_MAX); }
    else if (tci == TC_MIN) {
      c.tc = 0;
      c.thr = sat(c.thr, -1, THR_MIN, THR_MAX);
    } else {
      c.tc = tci;
    }
    bool scm = m.lcl == res, tgm = m.tage == res;
    if (m.ch == CH_HIGH) {
      if (scm) c.ch_hi = sat(c.ch_hi, 1, CH_MIN, CH_MAX);
      else if (tgm) c.ch_hi = sat(c.ch_hi, -1, CH_MIN, CH_MAX);
    } else if (m.ch == CH_MED) {
      if (scm) c.ch_med = sat(c.ch_med, 1, CH_MIN, CH_MAX);
      else if (tgm) c.ch_med = sat(c.ch_med, -1, CH_MIN, CH_MAX);
    }
    uint32_t range = uint32_t(pc >> 6) & 1023;
    if (res && target < pc) {                    // BrIMLI
      if ((c.lbp & 1024) && range == (c.lbp & 1023)) {
        if (c.br_imli != 1023) c.br_imli++;
      } else {
        c.bb_hist = ((c.bb_hist << 1) ^ (c.lbp & 1023) ^ range) & 1023;
        c.br_imli = 0;
      }
      c.lbp = 1024 | range;
    }
  }

 private:
  struct M {
    uint32_t idx[NT] = {};
    int ctr[NT] = {};
    int abs = 0, ch = CH_NONE;
    bool lcl = false, tage = false, fin = false;
  };
  static int sat(int v, int d, int lo, int hi) {
    if (d < 0 && v == lo) return v;
    if (d > 0 && v == hi) return v;
    return v + d;
  }
  static int wrap(int s) {
    s &= (1 << LSUM_BITS) - 1;
    return s >= (1 << (LSUM_BITS - 1)) ? s - (1 << LSUM_BITS) : s;
  }
  int8_t t_[NT][1024];
  PacScCtl* c_ = nullptr;
  M m_;
};

#endif  // PAC_SC_H
