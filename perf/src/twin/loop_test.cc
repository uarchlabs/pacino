// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Jeff Nye, uarchlabs.com
// SPDX-FileCopyrightText: 2026 Jeff Nye <jeff@uarchlabs.com>
//
// loop_test.cc -- THE DIRECTED TEST OF THE TWIN LOOP PREDICTOR'S MINIMUM
// TRIP COUNT (PERF-007 Phase 3, the proposed rule PAC_TWIN_LP_MINITR,
// pac_cfg.h). Usage: twin_loop_test <min_itr>; exit 0 when every check
// holds. Run at 1 (the proposal) it passes; at 0 (the rule as
// loop_pred.sv:402-406 has it) case Z fails, which is the finding.
//   Z  a backward branch taken once (allocation, loop_pred.sv:388-389),
//      then not taken at every instance: every exit at count 0. The
//      expected result is from the proposed rule: never trusted.
//   L  a loop of four taken iterations and an exit, repeated: trusted
//      from period 5 (derived at the check), and then every direction
//      predicted right (curs < past_itr), at either value.
// Each case uses a fresh predictor (setup, all entries zero: loop_pred_
// interfaces.md Reset State :137-146) and its own PC.
#include <cstdio>
#include <cstdlib>

#include "pac_loop.h"

static int fails = 0, checks = 0;

static void check(bool ok, const char* what) {
  checks++;
  if (!ok) {
    fails++;
    std::printf("FAIL %s\n", what);
  }
}

// One instance of the branch at pc (its own block start), target below it.
static bool step(PacLoop& lp, uint64_t pc, bool taken, bool& trusted) {
  bool p = lp.predict(pc);
  trusted = lp.is_loop();
  lp.update(taken, pc, pc - 0x40);
  return p;
}

int main(int argc, char** argv) {
  int min_itr = argc > 1 ? std::atoi(argv[1]) : 1;
  bool tr = false;

  // Z: allocation, then 20 exits at count 0.
  {
    PacLoop lp;
    lp.setup(min_itr);
    const uint64_t pc = 0x4c66b4;
    step(lp, pc, true, tr);
    check(lp.allocs() == 1, "Z allocates on the taken backward miss");
    int ever = 0;
    for (int i = 0; i < 20; i++) {
      step(lp, pc, false, tr);
      ever += tr;
    }
    std::printf("Z min_itr %d: trusted at %d of 20 zero-count exits\n",
                min_itr, ever);
    check(ever == 0, "Z an entry with exits at count 0 is never trusted");
  }

  // L: 8 periods of T T T T N.
  {
    PacLoop lp;
    lp.setup(min_itr);
    const uint64_t pc = 0x10200;
    int wrong_trusted = 0, trusted_n = 0, period_trusted = -1;
    for (int per = 0; per < 8; per++) {
      for (int i = 0; i < 5; i++) {
        bool out = i < 4;
        bool p = step(lp, pc, out, tr);
        if (tr) {
          trusted_n++;
          if (p != out) wrong_trusted++;
          if (period_trusted < 0) period_trusted = per;
        }
      }
    }
    std::printf("L min_itr %d: trusted %d of 40, wrong when trusted %d, "
                "first trusted in period %d\n", min_itr, trusted_n,
                wrong_trusted, period_trusted);
    // Period 0 allocates (count unknown, loop_pred.sv:414-422) and its
    // exit makes the count known; period 1's exit sets past_itr 4, cnf 0
    // (:407-409); the exits of periods 2, 3, 4 raise cnf to 1, 2, 3
    // (:402-405); so period 5 is the first trusted.
    check(period_trusted == 5, "L a four-trip loop is trusted from period 5");
    check(trusted_n == 15, "L trusted in periods 5-7, 15 instances");
    check(wrong_trusted == 0, "L a trusted four-trip loop is never wrong");
  }

  std::printf("loop test min_itr %d: %d checks, %d failed\n", min_itr,
              checks, fails);
  return fails ? 1 : 0;
}
