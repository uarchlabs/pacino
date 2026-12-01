// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Jeff Nye, uarchlabs.com
// SPDX-FileCopyrightText: 2026 Jeff Nye <jeff@uarchlabs.com>
//
// pac_loop.h -- PACINO'S LOOP PREDICTOR IN THE SOFTWARE TWIN (PERF-007
// Phase 3). One copy (bank) per slot; the rules, each cited where applied:
//   the table      256 entries, 4 ways, 64 sets; tag 14, iteration
//                  counts 14, confidence 2, age 8 (bp_cluster.md Loop
//                  Predictor :97-116; bp_defines_pkg.sv:136-146); an entry
//                  holds v, tag, past_itr, curr_itr, curs, curs_v, cnf, age
//                  (loop_pred.sv:107-116, 199; pacino_features.md 2.9: 68
//                  bits); reset all zero (loop_pred_interfaces.md Reset
//                  State :137-146)
//   the PC         the BLOCK START: every slot indexes from the one p0
//                  request PC (loop_pred_interfaces.md 65-74; bp_cluster.sv:
//                  1891, w_lp_pred_pc_p0 = ftq_pred_pc_p0); index
//                  pc ^ pc >> 1 ^ pc >> 4, tag pc ^ pc >> 6 ^ pc >> 12
//                  (loop_pred.sv:126-138)
//   trust          a hit with cnf == LP_CONF_LEVEL 3 and a known count;
//                  the direction curs < past_itr (bp_cluster.md :102-107;
//                  loop_pred_interfaces.md 398-473; loop_pred.sv:311-314,
//                  the p2 re-read, which is the prediction used)
//   the count      advanced at p2 by the slot's direction for a reachable
//                  conditional (bp_cluster.sv:2018-2021): taken steps it,
//                  saturating; not taken returns it to 0, known
//                  (loop_pred.sv:143-149). The RTL advances by the p2
//                  direction and restores the redirecting block's entry
//                  from its checkpoint by the corrected one (option A); the
//                  twin has no wrong path, so it advances by the outcome.
//   the update     read before write (loop_pred_interfaces.md 398-473;
//                  loop_pred.sv:346-424): the tag looked up again; trained
//                  from the carried count: taken at a known count >=
//                  past_itr -> cnf 0; an exit at a known count ==
//                  past_itr -> cnf++, age max; another exit at a known
//                  count -> cnf 0, past_itr the count; an unknown count
//                  trains nothing; curr_itr steps on taken, 0 on the exit
//   allocation     a miss, taken, backward (target < the BRANCH PC,
//                  ftq_upd_conv.sv:194): the victim (invalid, else age 0,
//                  else the first way above 0 younger than way 0, else way
//                  0; loop_pred_interfaces.md Victim selection :240-253);
//                  a valid victim with a non-zero age is not replaced, its
//                  age falls by one (BP-141)
//   who trains     every conditional, whoever decided it (ftq_resolve.sv:
//                  566, upd_lp_val for every COND)
#ifndef PAC_LOOP_H
#define PAC_LOOP_H

#include <cstdint>
#include <cstring>

#include "pac_cfg.h"

class PacLoop {
 public:
  static const int ENTRIES = 256, WAYS = 4, SETS = ENTRIES / WAYS;
  static const int TAG_BITS = 14, ITR_BITS = 14, CNF_BITS = 2,
                   AGE_BITS = 8;
  static const int CONF_LEVEL = (1 << CNF_BITS) - 1;
  static const uint32_t ITR_MAX = (1u << ITR_BITS) - 1;
  static const uint32_t AGE_MAX = (1u << AGE_BITS) - 1;

  // v + tag + past_itr + curr_itr + curs + curs_v + cnf + age.
  static long storage_bits() {
    return long(ENTRIES) *
           (1 + TAG_BITS + 3 * ITR_BITS + 1 + CNF_BITS + AGE_BITS);
  }

  void setup(int min_itr = PAC_TWIN_LP_MINITR) {
    std::memset(mem_, 0, sizeof(mem_));
    min_itr_ = min_itr;
  }

  // The p2 lookup of a block start: trusted (is_loop) and the direction.
  bool predict(uint64_t start) {
    M& m = m_;
    m = M{};
    m.idx = uint32_t(start ^ (start >> 1) ^ (start >> 4)) & (SETS - 1);
    m.tag = uint32_t(start ^ (start >> 6) ^ (start >> 12)) &
            ((1u << TAG_BITS) - 1);
    m.way = find(m.idx, m.tag);
    m.hit = m.way >= 0;
    if (m.hit) {
      const E& e = mem_[m.idx][m.way];
      m.curs = e.curs;
      m.curs_v = e.curs_v;
      m.is_loop = e.curs_v && e.cnf == CONF_LEVEL;
      m.tk = m.is_loop && e.curs < e.past_itr;
    }
    return m.tk;
  }

  bool is_loop() const { return m_.is_loop; }

  // The advance of the looked-up entry (p2) and the update, immediately:
  // res the outcome, pc the branch PC, target the resolved taken target.
  void update(bool res, uint64_t pc, uint64_t target) {
    const M& m = m_;
    if (m.hit) {                                 // the advance
      E& e = mem_[m.idx][m.way];
      if (!res) { e.curs = 0; e.curs_v = 1; }
      else if (e.curs != ITR_MAX) e.curs++;
    }
    int w = find(m.idx, m.tag);                  // read before write
    if (w >= 0) {
      E& e = mem_[m.idx][w];
      if (res) {
        if (e.curr_itr != ITR_MAX) e.curr_itr++;
        if (m.curs_v && m.curs >= e.past_itr) e.cnf = 0;
      } else {
        e.curr_itr = 0;
        if (m.curs_v) {
          if (m.curs == e.past_itr) {
            // PAC_TWIN_LP_MINITR (pac_cfg.h; TD#224): a count below it
            // builds no confidence (loop_pred.sv's update, LP_MIN_ITR,
            // BP-155). 0 is the rule before BP-155.
            if (m.curs < uint32_t(min_itr_)) e.cnf = 0;
            else if (e.cnf != CONF_LEVEL) e.cnf++;
            e.age = AGE_MAX;
          } else {
            e.cnf = 0;
            e.past_itr = m.curs;
          }
        }
      }
      return;
    }
    if (!(res && target < pc)) return;
    int v = victim(m.idx);
    E& e = mem_[m.idx][v];
    if (e.v && e.age != 0) { e.age--; blocked_++; return; }
    e = E{};
    e.v = 1;
    e.tag = m.tag;
    e.curr_itr = 1;
    e.age = AGE_MAX;
    allocs_++;
  }

  unsigned long long allocs() const { return allocs_; }
  unsigned long long blocked() const { return blocked_; }

 private:
  struct E {
    uint32_t v = 0, tag = 0, past_itr = 0, curr_itr = 0, curs = 0,
             curs_v = 0, cnf = 0, age = 0;
  };
  struct M {
    uint32_t idx = 0, tag = 0, curs = 0, curs_v = 0;
    int way = -1;
    bool hit = false, is_loop = false, tk = false;
  };
  // The lowest-indexed matching way (loop_pred.sv:253-259), or -1.
  int find(uint32_t idx, uint32_t tag) const {
    for (int w = 0; w < WAYS; w++)
      if (mem_[idx][w].v && mem_[idx][w].tag == tag) return w;
    return -1;
  }
  int victim(uint32_t idx) const {
    const E* s = mem_[idx];
    for (int w = 0; w < WAYS; w++)
      if (!s[w].v) return w;
    for (int w = 0; w < WAYS; w++)
      if (s[w].age == 0) return w;
    for (int w = 1; w < WAYS; w++)
      if (s[w].age < s[0].age) return w;
    return 0;
  }
  E mem_[SETS][WAYS];
  M m_;
  unsigned long long allocs_ = 0, blocked_ = 0;
  int min_itr_ = 0;
};

#endif  // PAC_LOOP_H
