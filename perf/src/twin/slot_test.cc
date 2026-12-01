// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Jeff Nye, uarchlabs.com
// SPDX-FileCopyrightText: 2026 Jeff Nye <jeff@uarchlabs.com>
//
// slot_test.cc -- THE DIRECTED TEST OF THE TWIN'S COPY SELECTION (BP-155
// Phase 2; pac_twin.h S1-S5). Built at PAC_TWIN_SLOTS 2 and 1 by make -C
// perf twin_slot_test. The program is driven through PacTwin as the CBP
// framework drives it (fetch for every instruction, predict for a
// conditional, resolve for every branch). Every expected value is written
// here from the rule it names, not computed by the code under test. Exit 0
// when every check passes.
//
// The program (CBP instructions are 4 bytes):
//   0x0ff0  jal 0x1000                  a block of one jump: 1 history bit
//   0x1000  nop
//   0x1004  X  beq, not taken
//   0x1008  C  beq, taken to 0x2000
//   0x2000  jal 0x1008
//   0x1008  C  beq, not taken           now the first branch from 0x1008
//   0x100c  jal 0x3000
//   0x3000  nop
//   0x3004  D  beq, not taken
//   0x3008  E  beq, taken to 0x2ff0     backward: slot 1 at two slots
//   0x2ff0  nop
// SC's CONTROL STATE IS ONE COPY (sc_decisions.md 8 :294-327; sc_cntrl.sv
// :31-39, 213): every slot's SC reads and trains the same threshold,
// choosers and BrIMLI state. E is the program's only taken backward
// conditional, so the BrIMLI rule (sc_decisions.md 8; pac_sc.h, "res &&
// target < pc") sets last_back_pc to 1024 | ((0x3008 >> 6) & 1023) =
// 0x4c0 at E's update, in the one shared copy. Copy 0 never trains a
// backward branch at two slots (X, C and D are not taken backward), so it
// reads 0x4c0 only if the state is shared.
// THE RULES. S1, B3, B5 (fe_decisions.md 10 :671-674; ftb_decisions.md 3
// :210-221): a branch's slot is its position among its block's branches.
//   At two slots: the block from 0x1000 holds X (slot 0) and C (slot 1);
//   the block from 0x1008 holds C (slot 0). So C is predicted and trained
//   by copy 1 the first time and copy 0 the second.
//   At one slot: an entry holds one branch, so C splits the block from
//   0x1000 at 0x1008 (B3) and is slot 0 from block start 0x1008 both
//   times.
// S4 (bp_history_decisions.md 3.1-3.3): the bundle is written when the
// block closes, so every prediction in a block sees the history as it was
// at the block start: at two slots C's first prediction sees the same
// history writes as X's (1: the jump's bit), not X's bit; the block's
// bundle then writes 2 bits (X, C). At one slot X's block closes (1 bit)
// before C's block opens, so C sees 2 writes.
// "Trained by the copy": each copy's prediction and update counts, which
// pac_twin.h steps where it indexes tage_[slot], sc_[slot], lp_[slot] and
// the fast path's (start, slot) field.
#include <cstdio>
#include <string>

#include "pac_twin.h"

namespace {

int g_checks = 0, g_fails = 0;

void expect(bool ok, const std::string& what) {
  g_checks++;
  std::printf("  %s %s\n", ok ? "ok  " : "FAIL", what.c_str());
  if (!ok) g_fails++;
}

PacTwin twin;

void nop(uint64_t pc) { twin.fetch(pc); }
void jal(uint64_t pc, uint64_t tgt) {
  twin.fetch(pc);
  twin.resolve(pc, false, true, tgt);
}
// A conditional: fetched, predicted, resolved.
void cond(uint64_t pc, bool tk, uint64_t tgt) {
  twin.fetch(pc);
  twin.predict(pc);
  twin.resolve(pc, true, tk, tk ? tgt : pc + 4);
}

std::string fmt(const char* f, unsigned long long a, unsigned long long b) {
  char m[160];
  std::snprintf(m, sizeof m, f, a, b);
  return m;
}

}  // namespace

int main() {
  const int K = PacTwin::SLOTS;
  std::printf("twin_slot_test K=%d\n", K);
  twin.setup("slot_test");

  jal(0x0ff0, 0x1000);
  nop(0x1000);

  cond(0x1004, false, 0);                                    // X
  unsigned long long x_push = twin.last_pushes();
  expect(twin.last_slot() == 0 && twin.last_start() == 0x1000,
         fmt("X: slot %llu start %#llx, expected slot 0 start 0x1000",
             twin.last_slot(), twin.last_start()));
  expect(x_push == 1, fmt("X: history writes seen %llu, expected %llu",
                          x_push, 1));
  expect(twin.npred(0) == 1 && twin.nupd(0) == 1,
         fmt("X: copy 0 predicted %llu, updated %llu, expected 1 and 1",
             twin.npred(0), twin.nupd(0)));

  cond(0x1008, true, 0x2000);                                // C, first
  if (K == 2) {
    expect(twin.last_slot() == 1 && twin.last_start() == 0x1000,
           fmt("C from 0x1000: slot %llu start %#llx, expected slot 1 "
               "start 0x1000", twin.last_slot(), twin.last_start()));
    expect(twin.npred(K - 1) == 1 && twin.nupd(K - 1) == 1,
           fmt("C from 0x1000: copy 1 predicted %llu, updated %llu, "
               "expected 1 and 1", twin.npred(K - 1), twin.nupd(K - 1)));
    expect(twin.npred(0) == 1 && twin.nupd(0) == 1,
           fmt("C from 0x1000: copy 0 untouched, predicted %llu updated "
               "%llu, expected 1 and 1", twin.npred(0), twin.nupd(0)));
    expect(twin.last_pushes() == x_push,
           fmt("C slot 1: history writes seen %llu, expected %llu (the "
               "block start's, without X's bit)", twin.last_pushes(),
               x_push));
    expect(twin.pushes() == x_push + 2,
           fmt("block 0x1000 closed: history writes %llu, expected %llu "
               "(X then C)", twin.pushes(), x_push + 2));
  } else {
    expect(twin.last_slot() == 0 && twin.last_start() == 0x1008,
           fmt("C at one slot: slot %llu start %#llx, expected slot 0 "
               "start 0x1008 (the split)", twin.last_slot(),
               twin.last_start()));
    expect(twin.npred(0) == 2 && twin.nupd(0) == 2,
           fmt("C at one slot: copy 0 predicted %llu, updated %llu, "
               "expected 2 and 2", twin.npred(0), twin.nupd(0)));
    expect(twin.last_pushes() == x_push + 1,
           fmt("C at one slot: history writes seen %llu, expected %llu "
               "(X's block closed first)", twin.last_pushes(), x_push + 1));
  }

  jal(0x2000, 0x1008);
  unsigned long long c2_push = twin.pushes();
  cond(0x1008, false, 0x2000);                               // C, second
  expect(twin.last_slot() == 0 && twin.last_start() == 0x1008,
         fmt("C from 0x1008: slot %llu start %#llx, expected slot 0 "
             "start 0x1008", twin.last_slot(), twin.last_start()));
  expect(twin.last_pushes() == c2_push,
         fmt("C from 0x1008: history writes seen %llu, expected %llu",
             twin.last_pushes(), c2_push));
  if (K == 2) {
    expect(twin.npred(0) == 2 && twin.nupd(0) == 2,
           fmt("C from 0x1008: copy 0 predicted %llu, updated %llu, "
               "expected 2 and 2", twin.npred(0), twin.nupd(0)));
    expect(twin.npred(K - 1) == 1 && twin.nupd(K - 1) == 1,
           fmt("C from 0x1008: copy 1 untouched, predicted %llu updated "
               "%llu, expected 1 and 1", twin.npred(K - 1),
               twin.nupd(K - 1)));
    expect(twin.slot_mask(0x1008) == 3,
           fmt("C's PC fell in slots mask %llu, expected %llu (both)",
               twin.slot_mask(0x1008), 3));
    expect(twin.slot_mask(0x1004) == 1,
           fmt("X's PC fell in slots mask %llu, expected %llu (slot 0)",
               twin.slot_mask(0x1004), 1));
  } else {
    expect(twin.npred(0) == 3 && twin.nupd(0) == 3,
           fmt("C at one slot: copy 0 predicted %llu, updated %llu, "
               "expected 3 and 3", twin.npred(0), twin.nupd(0)));
    expect(twin.slot_mask(0x1008) == 1,
           fmt("C's PC fell in slots mask %llu, expected %llu (slot 0)",
               twin.slot_mask(0x1008), 1));
  }
  jal(0x100c, 0x3000);
  nop(0x3000);

  // SC's shared control state. Start: no taken backward conditional yet.
  const unsigned long long LBP_E = 1024 | ((0x3008 >> 6) & 1023);
  cond(0x3004, false, 0);                                    // D
  expect(twin.sc_ctl(0).lbp == 0,
         fmt("before E: copy 0's SC last_back_pc %#llx, expected %#llx",
             twin.sc_ctl(0).lbp, 0));
  cond(0x3008, true, 0x2ff0);                                // E
  if (K == 2)
    expect(twin.last_slot() == 1 && twin.last_start() == 0x3000,
           fmt("E: slot %llu start %#llx, expected slot 1 start 0x3000",
               twin.last_slot(), twin.last_start()));
  expect(twin.sc_ctl(0).lbp == LBP_E,
         fmt("after E: copy 0's SC last_back_pc %#llx, expected %#llx (the "
             "shared state)", twin.sc_ctl(0).lbp, LBP_E));
  expect(twin.sc_ctl(K - 1).lbp == LBP_E,
         fmt("after E: copy %llu's SC last_back_pc %#llx, expected the "
             "same", K - 1, twin.sc_ctl(K - 1).lbp));
  nop(0x2ff0);

  std::printf("twin_slot_test K=%d: %d checks, %d failed\n", K, g_checks,
              g_fails);
  return g_fails ? 1 : 0;
}
