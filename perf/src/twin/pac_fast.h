// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Jeff Nye, uarchlabs.com
// SPDX-FileCopyrightText: 2026 Jeff Nye <jeff@uarchlabs.com>
//
// pac_fast.h -- THE FTB FAST PATH IN THE SOFTWARE TWIN (PERF-007 Phase 3).
// One 3-bit conf counter per conditional field, keyed by (block start,
// slot): the ideal FTB holds one entry per start (pac_block.h), unbounded
// (twin_plan.md 10.1). The rules, each cited where applied:
//   the counter    3-bit saturating bimodal, the direction its MSB
//                  (ftb_confidence_override_rules.md 2 :51-60, 3.1 :71-75)
//   allocation     weak in the resolved direction, 100 taken, 011 not
//                  taken, at the branch's first resolution (rules 7 :205-
//                  215; ftb_decisions.md 5.4 :789-793); a fresh field never
//                  fires (7 :217-222)
//   training       the bimodal step toward the outcome on every
//                  resolution, whoever decided the branch (rules 3.2-3.3
//                  :97-112); the RTL's scheduler drops some LOW updates
//                  (3.2 :85-95), an update the twin does not drop (the
//                  front end, twin_plan.md 10.2)
//   the fast path  fires when the field is saturated (000 or 111) and
//                  ftb_fastpath_en (rules 4.1 :129-136, 5 :170-182): the
//                  FTB direction stands and no TAGE or SC override applies
//                  (4.2 :140-145); a trusted loop prediction stands over it
//                  (4.3 :159-164; bp_cluster.sv:1098-1104)
//   TAGE and SC    still requested and trained (rules 6 :188-197)
// Not counted in N: the conf fields live in the FTB (pacino_features.md
// 2.9). keys() * 3 is their storage in a trace.
#ifndef PAC_FAST_H
#define PAC_FAST_H

#include <cstdint>
#include <unordered_map>

class PacFast {
 public:
  static const int CONF_BITS = 3;              // FTB_CONF_WIDTH
  static const uint8_t SAT_TKN = 7, SAT_NTK = 0;
  static const uint8_t INIT_TKN = 4, INIT_NTK = 3;   // FTB_CONF_INIT_*

  static uint64_t key(uint64_t start, int slot) {
    return (start << 1) | uint64_t(slot & 1);
  }

  // Whether the field fires, and its direction (the MSB).
  bool fires(uint64_t k, bool& dir) const {
    auto it = c_.find(k);
    if (it == c_.end()) return false;
    dir = (it->second >> (CONF_BITS - 1)) & 1;
    return it->second == SAT_TKN || it->second == SAT_NTK;
  }

  void update(uint64_t k, bool res) {
    auto it = c_.find(k);
    if (it == c_.end()) {
      c_[k] = res ? INIT_TKN : INIT_NTK;
      return;
    }
    uint8_t& c = it->second;
    if (res) { if (c != SAT_TKN) c++; }
    else if (c != SAT_NTK) c--;
  }

  size_t keys() const { return c_.size(); }

 private:
  std::unordered_map<uint64_t, uint8_t> c_;
};

#endif  // PAC_FAST_H
