// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Jeff Nye, uarchlabs.com
// SPDX-FileCopyrightText: 2026 Jeff Nye <jeff@uarchlabs.com>
//
// pac_block.h -- PACINO'S PREDICTION BLOCKS IN THE SOFTWARE TWIN (PERF-007
// Phase 2). An ideal FTB (one entry per block start, unbounded, never
// evicted; twin_plan.md 9.2 option A) and the walk that forms the blocks
// of a trace from it, at NUM_PRED_SLOTS K = 1 or 2.
//
// THE RULES, each cited where the code applies it:
//   B1  a prediction block is 32 bytes, FTB_BLOCK_BYTES, unaligned, from
//       the lookup PC (ftb_decisions.md 2.3 :132-134; bp_cluster.md Block
//       width :48, :67-70)
//   B2  the block runs from the lookup PC to the fallthrough; an entry's
//       end is start + FTB_BLOCK_BYTES on allocation, a written jump's
//       resolved end, or a split point, and it only moves down; a
//       resolution at or after the end changes nothing (ftb_decisions.md 3
//       :202-203, :235-241; 5.4 :799-804)
//   B3  THE SPLIT: an entry never holds more than NUM_PRED_SLOTS branches;
//       the lowest positions are kept and the end becomes the PC of the
//       lowest-position branch not kept, which starts the next block; a
//       jump not kept clears the jump field and the end stops before it;
//       the same whatever order the branches resolve in (ftb_decisions.md
//       3 :210-221)
//   B4  every branch is tracked, conditional or jump, taken or not
//       (ftb_decisions.md 5.1-5.2 :694-742); at one slot an entry holds
//       one branch, conditional or jump; at two, two in any mix (3 :215-
//       216)
//   B5  positions from the block start, slots in program order: slot 0 is
//       the first branch (ftb_decisions.md 4.6 :577-581, 5.4a :808-822;
//       fe_decisions.md 10 :684-694)
//   B6  the successor: the first taken slot's target, else the
//       fallthrough (fe_decisions.md 2.4 :239-247); a jump is taken
//       (bp_cluster.sv:1112)
//   B7  the history bundle: one bit per branch up to and including the
//       first taken one, slot 0 first; GHR bit the direction, PHR bit
//       pc[2] ^ pc[3] of the branch PC (bp_history_decisions.md 3.1-3.2
//       :146-176, 3.5 D16 :351-355; bp_history_interfaces.md :195-206;
//       bp_cluster.sv:965-984). The twin's bits are the resolved ones:
//       the history is corrected on every redirect (3.5 :295-299), and
//       the twin has no wrong path.
// THE IDEAL FTB, as the PA reads 9.2: a branch is placed in its entry
// before it is predicted, by B3, so every branch the trace reaches is held
// and predicted; no cold or capacity miss enters the twin.
//
// THE TRACE. The CBP framework's instructions are 4 bytes: a conditional
// is taken when next_pc != pc + 4 (tools/cbp2025/lib/bp.cc:85). So a
// jump's resolved end is its PC + 4.
#ifndef PAC_BLOCK_H
#define PAC_BLOCK_H

#include <cstdint>
#include <functional>
#include <unordered_map>

namespace pb {

static const uint64_t BLOCK_BYTES = 32;  // FTB_BLOCK_BYTES (B1)
static const uint64_t INSTR_BYTES = 4;   // the CBP trace (above)
static const int MAXK = 2;               // NUM_PRED_SLOTS 1 or 2

enum Kind { COND = 0, JUMP = 1 };
// Why a block ended:
//   TAKEN  a taken branch (B6): the next block starts at its target
//   SPLIT  the entry's end below start + 32 (B2, B3): the next block
//          starts at the first branch not kept
//   FALL   start + 32 reached (B1, B2): the next block starts there
//   TRAP   an instruction neither sequential nor after a taken branch:
//          the trace's exception entry or return after a non-branch
//          (PERF-007 found them: web_11, first at instruction 1006, to
//          0x80000d00; 329 there, equal to the harness's trap_redirects).
//          The RTL takes each as an RC_TRAP redirect to the trace's next
//          PC (perf/src/harness/perf_fe.cc:55-56), so a new block starts
//          at that PC; the block before it ends at the instruction after
//          the last one fetched, with the branches it held.
enum Why { TAKEN = 0, SPLIT = 1, FALL = 2, TRAP = 3, NWHY = 4 };

struct Br {
  uint64_t pc;
  int kind;
  int slot;
  bool taken;
};

// One block as the walk closed it: its start, its end, its branches in
// slot order (B5) and why it ended.
struct Block {
  uint64_t start = 0, end = 0;
  int n = 0;
  Br br[MAXK] = {};
  Why why = FALL;
};

// One ideal FTB entry: the branches it holds in ascending position (B5)
// and its end (B2).
struct Entry {
  int n = 0;
  uint64_t pc[MAXK + 1] = {};
  int kind[MAXK + 1] = {};
  uint64_t end = 0;
};

template <int K>
class IdealFtb {
 public:
  // The entry of a block start; an allocation ends at start + 32 (B2).
  Entry& get(uint64_t start) {
    auto it = e_.find(start);
    if (it != e_.end()) return it->second;
    Entry& x = e_[start];
    x.end = start + BLOCK_BYTES;
    return x;
  }

  // A branch resolved in the block from start (B2, B3, B4).
  void insert(uint64_t start, uint64_t pc, int kind) {
    Entry& x = get(start);
    if (pc < start || pc >= x.end) return;     // B2: past the end, nothing
    for (int i = 0; i < x.n; i++)
      if (x.pc[i] == pc) return;               // held already
    int i = x.n++;
    while (i > 0 && x.pc[i - 1] > pc) {        // ascending position (B5)
      x.pc[i] = x.pc[i - 1];
      x.kind[i] = x.kind[i - 1];
      i--;
    }
    x.pc[i] = pc;
    x.kind[i] = kind;
    if (x.n > K) {                             // B3: the split
      x.n = K;
      lower(x, x.pc[K]);                       // the end: first not kept
    }
    // B2: a written jump's resolved end (it ends the block, B6).
    for (int j = 0; j < x.n; j++)
      if (x.kind[j] == JUMP) lower(x, x.pc[j] + INSTR_BYTES);
  }

  // The slot that holds pc in the entry of start, or -1.
  int slot(uint64_t start, uint64_t pc) {
    Entry& x = get(start);
    for (int i = 0; i < x.n; i++)
      if (x.pc[i] == pc) return i;
    return -1;
  }

  size_t size() const { return e_.size(); }

 private:
  static void lower(Entry& x, uint64_t e) {    // B2: only moves down
    if (e < x.end) x.end = e;
  }
  std::unordered_map<uint64_t, Entry> e_;
};

// The walk: the blocks of the instruction stream, in program order, from
// the ideal FTB. fetch() for every instruction, branch() for every branch
// before it is predicted, resolve() after it. close() hands each finished
// block to the listener.
template <int K>
class Walk {
 public:
  using Listener = std::function<void(const Block&)>;
  void listen(Listener f) { on_close_ = std::move(f); }

  void fetch(uint64_t pc) {
    if (!open_) {
      // B1: the lookup PC is the target of the taken branch (or the
      // first instruction of the trace).
      if (have_next_ && pc != next_) { count_[TRAP]++; }
      open(pc);
    } else if (pc != expect_) {
      note_disc(pc);
      close(TRAP, expect_);
      open(pc);
    }
    boundary(pc);
    expect_ = pc + INSTR_BYTES;
    ninstr_++;
  }

  // The first TRAP cases, to locate them: the instruction number, the PC
  // expected and the PC fetched.
  static const int NDISC = 8;
  struct Disc { uint64_t n, expect, pc; };
  int ndisc() const { return ndisc_ < NDISC ? ndisc_ : NDISC; }
  const Disc& disc(int i) const { return disc_[i]; }

  // A branch at pc, before its prediction: placed in its entry (the ideal
  // FTB), and its block and slot returned.
  const Br& branch(uint64_t pc, int kind) {
    ftb_.insert(start_, pc, kind);
    boundary(pc);                              // B3: a split ends here
    ftb_.insert(start_, pc, kind);
    int s = ftb_.slot(start_, pc);
    if (s != cur_.n) mismatch_++;              // B5: never expected
    Br& b = cur_.br[cur_.n < MAXK ? cur_.n : MAXK - 1];
    b.pc = pc;
    b.kind = kind;
    b.slot = s;
    b.taken = false;
    if (cur_.n < K) cur_.n++;
    return b;
  }

  // The resolution of the branch just placed (B6).
  void resolve(uint64_t pc, bool taken, uint64_t next_pc) {
    cur_.br[cur_.n - 1].taken = taken;
    if (taken) {
      close(TAKEN, pc + INSTR_BYTES);
      have_next_ = true;
      next_ = next_pc;
    }
  }

  uint64_t start() const { return start_; }
  bool is_open() const { return open_; }
  uint64_t count(Why w) const { return count_[w]; }
  uint64_t blocks() const { return blocks_; }
  uint64_t mismatches() const { return mismatch_; }
  IdealFtb<K>& ftb() { return ftb_; }

 private:
  void note_disc(uint64_t pc) {
    if (ndisc_ < NDISC) disc_[ndisc_] = {ninstr_, expect_, pc};
    ndisc_++;
  }
  // B1, B2: a sequential instruction at or past the entry's end begins the
  // next block, at that end.
  void boundary(uint64_t pc) {
    for (;;) {
      uint64_t e = ftb_.get(start_).end;
      if (pc < e) return;
      close(e < start_ + BLOCK_BYTES ? SPLIT : FALL, e);
      open(e);
    }
  }
  void open(uint64_t s) {
    start_ = s;
    cur_ = Block{};
    cur_.start = s;
    open_ = true;
  }
  void close(Why w, uint64_t end) {
    cur_.end = end;
    cur_.why = w;
    count_[w]++;
    blocks_++;
    open_ = false;
    have_next_ = false;
    if (on_close_) on_close_(cur_);
  }

  IdealFtb<K> ftb_;
  Block cur_;
  uint64_t start_ = 0, expect_ = 0, next_ = 0;
  bool open_ = false, have_next_ = false;
  uint64_t count_[NWHY] = {}, blocks_ = 0, mismatch_ = 0, ninstr_ = 0;
  Disc disc_[NDISC] = {};
  int ndisc_ = 0;
  Listener on_close_;
};

}  // namespace pb

#endif  // PAC_BLOCK_H
