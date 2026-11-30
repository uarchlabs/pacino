// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Jeff Nye, uarchlabs.com
// SPDX-FileCopyrightText: 2026 Jeff Nye <jeff@uarchlabs.com>
//
// block_test.cc -- THE DIRECTED TEST OF THE TWIN'S BLOCK FORMATION
// (PERF-007 Phase 2; pac_block.h). Built and run by make -C perf
// twin_block_test. One case per rule, each at NUM_PRED_SLOTS 1 and 2. Every
// expected block is written here by hand from the rule it names, not
// computed by the code under test. Exit 0 when every check passes, 1
// otherwise.
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "pac_block.h"

namespace {

int g_checks = 0, g_fails = 0;

void expect(bool ok, const std::string& what) {
  g_checks++;
  if (!ok) {
    g_fails++;
    std::printf("  FAIL %s\n", what.c_str());
  }
}

// One instruction of a directed program: a non-branch (kind -1), a
// conditional or a jump; taken and next for a branch.
struct In {
  uint64_t pc;
  int kind;
  bool taken;
  uint64_t next;
};

// One expected branch: its PC, slot and direction.
struct XB {
  uint64_t pc;
  int slot;
  bool taken;
};
// One expected block.
struct XBlk {
  uint64_t start, end;
  pb::Why why;
  std::vector<XB> br;
};

void seq(std::vector<In>& p, uint64_t from, uint64_t to) {
  for (uint64_t a = from; a < to; a += pb::INSTR_BYTES)
    p.push_back({a, -1, false, a + pb::INSTR_BYTES});
}
void br(std::vector<In>& p, uint64_t pc, int kind, bool taken,
        uint64_t target) {
  p.push_back({pc, kind, taken, taken ? target : pc + pb::INSTR_BYTES});
}

const char* why_name(pb::Why w) {
  static const char* n[] = {"TAKEN", "SPLIT", "FALL", "TRAP"};
  return n[w];
}

// Run a program through the walk at K slots; compare every closed block.
template <int K>
void run(const char* name, const std::vector<In>& prog,
         const std::vector<XBlk>& want) {
  std::printf("%s K=%d\n", name, K);
  pb::Walk<K> w;
  std::vector<pb::Block> got;
  w.listen([&](const pb::Block& b) { got.push_back(b); });
  for (const In& i : prog) {
    w.fetch(i.pc);
    if (i.kind >= 0) {
      w.branch(i.pc, i.kind);
      w.resolve(i.pc, i.taken, i.next);
    }
  }
  char m[256];
  std::snprintf(m, sizeof m, "%zu blocks closed, %zu expected", got.size(),
                want.size());
  expect(got.size() == want.size(), m);
  for (size_t k = 0; k < got.size() && k < want.size(); k++) {
    const pb::Block& g = got[k];
    const XBlk& x = want[k];
    std::snprintf(m, sizeof m,
                  "block %zu: start %#llx end %#llx %s n %d, expected "
                  "start %#llx end %#llx %s n %zu", k,
                  (unsigned long long)g.start, (unsigned long long)g.end,
                  why_name(g.why), g.n, (unsigned long long)x.start,
                  (unsigned long long)x.end, why_name(x.why), x.br.size());
    bool ok = g.start == x.start && g.end == x.end && g.why == x.why &&
              g.n == int(x.br.size());
    for (int b = 0; ok && b < g.n; b++)
      ok = g.br[b].pc == x.br[b].pc && g.br[b].slot == x.br[b].slot &&
           g.br[b].taken == x.br[b].taken;
    expect(ok, m);
  }
  expect(w.count(pb::TRAP) == 0, "no discontinuity");
  expect(w.mismatches() == 0, "every slot is the branch's program order");
}

// An entry's branches and end, against the expected ones.
template <int K>
void entry_is(pb::IdealFtb<K>& f, uint64_t s, std::vector<uint64_t> pcs,
              uint64_t end, const std::string& what) {
  pb::Entry& e = f.get(s);
  bool ok = e.end == end && e.n == int(pcs.size());
  for (int i = 0; ok && i < e.n; i++) ok = e.pc[i] == pcs[i];
  char m[256];
  std::snprintf(m, sizeof m, "%s: n %d end %#llx, expected n %zu end %#llx",
                what.c_str(), e.n, (unsigned long long)e.end, pcs.size(),
                (unsigned long long)end);
  expect(ok, m);
}

// ---------------------------------------------------------------------
// C1 THE SPLIT, ftb_decisions.md 3 :210-221: a branch beyond the slot
// count ends the block at its PC and starts the next block there. Three
// not-taken conditionals and a taken jump in 32 bytes from 0x1000.
template <int K>
void c1_split() {
  std::vector<In> p;
  seq(p, 0x1000, 0x1004);
  br(p, 0x1004, pb::COND, false, 0);
  seq(p, 0x1008, 0x100c);
  br(p, 0x100c, pb::COND, false, 0);
  seq(p, 0x1010, 0x1014);
  br(p, 0x1014, pb::COND, false, 0);
  seq(p, 0x1018, 0x101c);
  br(p, 0x101c, pb::JUMP, true, 0x8000);
  seq(p, 0x8000, 0x8004);
  std::vector<XBlk> want;
  if (K == 1)  // one branch per entry: each next branch splits
    want = {{0x1000, 0x100c, pb::SPLIT, {{0x1004, 0, false}}},
            {0x100c, 0x1014, pb::SPLIT, {{0x100c, 0, false}}},
            {0x1014, 0x101c, pb::SPLIT, {{0x1014, 0, false}}},
            {0x101c, 0x1020, pb::TAKEN, {{0x101c, 0, true}}}};
  else         // two per entry: the third branch splits
    want = {{0x1000, 0x1014, pb::SPLIT,
             {{0x1004, 0, false}, {0x100c, 1, false}}},
            {0x1014, 0x1020, pb::TAKEN,
             {{0x1014, 0, false}, {0x101c, 1, true}}}};
  run<K>("C1 split, ftb_decisions.md 3 :210-221", p, want);
}

// C2 THE END ONLY MOVES DOWN, ftb_decisions.md 3 :235-241 (and 5.4
// :799-804): the end is start + 32 on allocation, a split point or a
// written jump's end, and a resolution at or after the end changes
// nothing.
template <int K>
void c2_end_down() {
  std::printf("C2 end only moves down, ftb_decisions.md 3 :235-241 K=%d\n",
              K);
  pb::IdealFtb<K> f;
  const uint64_t S = 0x2000;
  entry_is<K>(f, S, {}, 0x2020, "allocated: start + 32");
  f.insert(S, 0x2010, pb::COND);
  entry_is<K>(f, S, {0x2010}, 0x2020, "0x2010 held, end start + 32");
  f.insert(S, 0x2004, pb::COND);
  if (K == 1)
    entry_is<K>(f, S, {0x2004}, 0x2010, "0x2004 kept, end at 0x2010");
  else
    entry_is<K>(f, S, {0x2004, 0x2010}, 0x2020, "both held");
  f.insert(S, 0x2008, pb::COND);
  if (K == 1)  // below the end, not kept: the end moves down to it
    entry_is<K>(f, S, {0x2004}, 0x2008, "0x2008 not kept: end 0x2008");
  else
    entry_is<K>(f, S, {0x2004, 0x2008}, 0x2010, "0x2010 out: end 0x2010");
  f.insert(S, 0x2018, pb::COND);  // at or after the end: nothing
  if (K == 1)
    entry_is<K>(f, S, {0x2004}, 0x2008, "0x2018 past the end: unchanged");
  else
    entry_is<K>(f, S, {0x2004, 0x2008}, 0x2010,
                "0x2018 past the end: unchanged");
  // A written jump's resolved end, then a branch past it.
  const uint64_t J = 0x2100;
  f.insert(J, 0x2110, pb::JUMP);
  entry_is<K>(f, J, {0x2110}, 0x2114, "jump: end its PC + 4");
  f.insert(J, 0x2118, pb::COND);
  entry_is<K>(f, J, {0x2110}, 0x2114, "past the jump: unchanged");
}

// C3 THE RESULT IS THE SAME WHATEVER THE RESOLVE ORDER, ftb_decisions.md
// 3 :220-221: two conditionals and a jump of one block, inserted in all
// six orders.
template <int K>
void c3_order() {
  std::printf("C3 resolve order, ftb_decisions.md 3 :220-221 K=%d\n", K);
  const uint64_t S = 0x3000;
  const uint64_t pc[3] = {0x3004, 0x300c, 0x3014};
  const int kd[3] = {pb::COND, pb::COND, pb::JUMP};
  const int ord[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2},
                         {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
  for (const auto& o : ord) {
    pb::IdealFtb<K> f;
    for (int i : o) f.insert(S, pc[i], kd[i]);
    char m[64];
    std::snprintf(m, sizeof m, "order %d%d%d", o[0], o[1], o[2]);
    if (K == 1)  // 0x3004 kept; the end the next branch's PC
      entry_is<K>(f, S, {0x3004}, 0x300c, m);
    else         // both conditionals; the jump not kept: end before it
      entry_is<K>(f, S, {0x3004, 0x300c}, 0x3014, m);
  }
}

// C4 A TAKEN BRANCH ENDS THE BLOCK, fe_decisions.md 2.4 :239-247; the
// bundle stops at the first taken slot, bp_history_decisions.md 3.5 D16
// :351-355. The block from 0x4000 is walked twice: 0x4004 not taken and
// 0x4008 taken, then 0x4004 taken (0x4008 is off the path); then a jump.
template <int K>
void c4_taken() {
  std::vector<In> p;
  seq(p, 0x4000, 0x4004);
  br(p, 0x4004, pb::COND, false, 0);
  br(p, 0x4008, pb::COND, true, 0x4000);
  seq(p, 0x4000, 0x4004);
  br(p, 0x4004, pb::COND, true, 0x5000);
  seq(p, 0x5000, 0x5004);
  br(p, 0x5004, pb::JUMP, true, 0x6000);
  seq(p, 0x6000, 0x6004);
  std::vector<XBlk> want;
  if (K == 1)
    want = {{0x4000, 0x4008, pb::SPLIT, {{0x4004, 0, false}}},
            {0x4008, 0x400c, pb::TAKEN, {{0x4008, 0, true}}},
            {0x4000, 0x4008, pb::TAKEN, {{0x4004, 0, true}}},
            {0x5000, 0x5008, pb::TAKEN, {{0x5004, 0, true}}}};
  else
    want = {{0x4000, 0x400c, pb::TAKEN,
             {{0x4004, 0, false}, {0x4008, 1, true}}},
            {0x4000, 0x4008, pb::TAKEN, {{0x4004, 0, true}}},
            {0x5000, 0x5008, pb::TAKEN, {{0x5004, 0, true}}}};
  run<K>("C4 taken ends the block, fe_decisions.md 2.4 :239-247", p, want);
}

// C5 A BLOCK WITH NO BRANCH ENDS AT START + 32, bp_cluster.md Block width
// :48 and :67-70 (the base is the lookup PC; no resync to alignment);
// ftb_decisions.md 2.3 :132-134, 5.4 :799. The stream starts at the
// unaligned target 0x7004.
template <int K>
void c5_fall() {
  std::vector<In> p;
  br(p, 0x6ffc, pb::JUMP, true, 0x7004);
  seq(p, 0x7004, 0x7044);
  br(p, 0x7044, pb::JUMP, true, 0x9000);
  seq(p, 0x9000, 0x9004);
  std::vector<XBlk> want = {
      {0x6ffc, 0x7000, pb::TAKEN, {{0x6ffc, 0, true}}},
      {0x7004, 0x7024, pb::FALL, {}},
      {0x7024, 0x7044, pb::FALL, {}},
      {0x7044, 0x7048, pb::TAKEN, {{0x7044, 0, true}}}};
  run<K>("C5 no branch: start + 32, bp_cluster.md Block width :48", p,
         want);
}

// C6 SLOT 0 IS THE FIRST BRANCH IN PROGRAM ORDER, ftb_decisions.md 5.4a
// :808-822, fe_decisions.md 10 :684-687 (the jump takes the lowest slot
// with no conditional). A conditional then a jump, walked twice; and the
// entry filled in the reverse order.
template <int K>
void c6_slot0() {
  std::vector<In> p;
  br(p, 0x8000, pb::COND, false, 0);
  br(p, 0x8004, pb::JUMP, true, 0x8000);
  br(p, 0x8000, pb::COND, true, 0xa000);
  seq(p, 0xa000, 0xa004);
  std::vector<XBlk> want;
  if (K == 1)
    want = {{0x8000, 0x8004, pb::SPLIT, {{0x8000, 0, false}}},
            {0x8004, 0x8008, pb::TAKEN, {{0x8004, 0, true}}},
            {0x8000, 0x8004, pb::TAKEN, {{0x8000, 0, true}}}};
  else
    want = {{0x8000, 0x8008, pb::TAKEN,
             {{0x8000, 0, false}, {0x8004, 1, true}}},
            {0x8000, 0x8004, pb::TAKEN, {{0x8000, 0, true}}}};
  run<K>("C6 slot 0 first, ftb_decisions.md 5.4a :808-822", p, want);
  pb::IdealFtb<K> f;
  f.insert(0x8000, 0x8004, pb::JUMP);
  f.insert(0x8000, 0x8000, pb::COND);
  expect(f.slot(0x8000, 0x8000) == 0, "reverse fill: the conditional slot 0");
  expect(f.slot(0x8000, 0x8004) == (K == 1 ? -1 : 1),
         K == 1 ? "reverse fill: the jump not kept at one slot"
                : "reverse fill: the jump slot 1");
}

template <int K>
void all() {
  c1_split<K>();
  c2_end_down<K>();
  c3_order<K>();
  c4_taken<K>();
  c5_fall<K>();
  c6_slot0<K>();
}

}  // namespace

int main() {
  all<1>();
  all<2>();
  std::printf("twin_block_test: %d checks, %d failed\n", g_checks, g_fails);
  return g_fails ? 1 : 0;
}
