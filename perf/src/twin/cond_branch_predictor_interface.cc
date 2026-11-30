// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Jeff Nye, uarchlabs.com
// SPDX-FileCopyrightText: 2026 Jeff Nye <jeff@uarchlabs.com>
//
// The CBP2025 interface of the pacino software twin (pac_twin.h; PERF-005
// Phase 4, restructured by PERF-007). The framework calls, per instruction
// in program order (lib/uarchsim.cc step, :684 and :770):
// notify_instr_fetch for every piece, then get_cond_dir_prediction for a
// conditional, then spec_update for every branch right after its
// prediction, with the resolved direction and the next PC (lib/bp.cc:73-
// 168). The twin forms its blocks from the fetches, predicts, and updates
// at spec_update (immediately). The decode, execute and commit
// notifications do nothing. PAC_TWIN_NAME is the entry's name, printed
// with its storage count to stderr (the runner keeps stderr in the log).
//
// THE PREDICTION DUMP (PERF-007, for tracing a move between two twins to
// its first differing prediction): PACINO_TWIN_PDUMP=<file> writes one line
// per conditional at its spec_update, "<instruction number> <pc>
// <prediction> <outcome>", for the first
// PACINO_TWIN_PDUMP_MAX conditionals (default 1000000). Off by default; it
// changes no prediction.
#include <cstdio>
#include <cstdlib>

#include "lib/sim_common_structs.h"
#include "pac_twin.h"

#ifndef PAC_TWIN_NAME
#define PAC_TWIN_NAME "pac_twin"
#endif

static PacTwin twin;
static FILE* pdump = nullptr;
static unsigned long long pdump_max = 1000000, pdump_n = 0, ninstr = 0;

void beginCondDirPredictor() {
  twin.setup(PAC_TWIN_NAME);
  const char* p = std::getenv("PACINO_TWIN_PDUMP");
  if (p && p[0]) pdump = std::fopen(p, "w");
  const char* m = std::getenv("PACINO_TWIN_PDUMP_MAX");
  if (m && m[0]) pdump_max = std::strtoull(m, nullptr, 10);
}

void notify_instr_fetch(uint64_t, uint8_t piece, uint64_t pc,
                        const uint64_t) {
  if (piece == 0) {
    twin.fetch(pc);
    ninstr++;
  }
}

bool get_cond_dir_prediction(uint64_t, uint8_t, uint64_t pc,
                             const uint64_t) {
  return twin.predict(pc);
}

void spec_update(uint64_t, uint8_t, uint64_t pc, InstClass inst_class,
                 const bool resolve_dir, const bool pred_dir,
                 const uint64_t next_pc) {
  if (pdump && pdump_n < pdump_max &&
      inst_class == InstClass::condBranchInstClass) {
    std::fprintf(pdump, "%llu %#llx %d %d\n", ninstr, (unsigned long long)pc,
                 int(pred_dir), int(resolve_dir));
    pdump_n++;
  }
  twin.resolve(pc, inst_class == InstClass::condBranchInstClass, resolve_dir,
               next_pc);
}

void notify_instr_decode(uint64_t, uint8_t, uint64_t, const DecodeInfo&,
                         const uint64_t) {}

void notify_agen_complete(uint64_t, uint8_t, uint64_t, const DecodeInfo&,
                          const uint64_t, const uint64_t, const uint64_t) {}

void notify_instr_execute_resolve(uint64_t, uint8_t, uint64_t, const bool,
                                  const ExecuteInfo&, const uint64_t) {}

void notify_instr_commit(uint64_t, uint8_t, uint64_t, const bool,
                         const ExecuteInfo&, const uint64_t) {}

void endCondDirPredictor() {
  twin.finish();
  if (pdump) std::fclose(pdump);
}
