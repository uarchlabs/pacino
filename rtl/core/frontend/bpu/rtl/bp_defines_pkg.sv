// ===================================================================
// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Jeff Nye, uarchlabs.com
// SPDX-FileCopyrightText: 2026 Jeff Nye <jeff@uarchlabs.com>
// ===================================================================
// FILE:    bp_defines_pkg.sv
// DATE:    2026-05-14
// CONTACT: Jeff Nye
// -------------------------------------------------------------------
// Branch predictor cluster package: parameters
// All BP cluster modules import this package.
// ===================================================================
`ifndef BP_DEFINES_PKG_SV
`define BP_DEFINES_PKG_SV

package bp_defines_pkg;

  // ================================================================
  // :Global parameters:
  // ================================================================
  // VA_WIDTH: fetch address width. 59, ruled session-085 (fe_decisions.md
  // FE-19, mmu_decisions.md MMU-20; built BP-145). With H mandatory and
  // an Sv57x4 G-stage, a V=1 fetch PC under vsatp.MODE=Bare is a
  // ZERO-extended 59-bit guest physical address. It was 41, from
  // Sv39x4, ruled session-070 (TD#122).
  parameter int VA_WIDTH          = 59;
  parameter int GHR_WIDTH         = 256; // global history register width
  parameter int PHR_WIDTH         = 32;  // path history register width
  parameter int GHIST_PTR_BITS    = $clog2(GHR_WIDTH); // = 8
  parameter int PHIST_PTR_BITS    = $clog2(PHR_WIDTH);  // = 5
  parameter int FTQ_DEPTH         = 64;  // fetch target queue depth

  // RESET_VECTOR: the PC the FTQ issues its first prediction request
  // from. The privileged specification leaves the reset PC
  // implementation defined; 0x8000_0000 is the RISC-V convention for
  // the base of main memory and the target of the Spike boot ROM.
  // Override at elaboration for a different memory map.
  // Must be FTB_BLOCK_BYTES aligned: an unaligned value makes the
  // first fetch a partial block, and the FTB and uBTB both index on
  // the block-aligned PC. 0x8000_0000 satisfies this.
  parameter logic [VA_WIDTH-1:0] RESET_VECTOR = VA_WIDTH'('h8000_0000);
  parameter int FETCH_BLOCK_BYTES = 64;  // fetch block size in bytes
  // PC_HASH_SHIFT: the low PC bits dropped before a predictor index
  // or tag hash. TAGE and ITTAGE form (pc >> PC_HASH_SHIFT). The SC
  // does not: its index takes inp_pc_p2 = PC[VA_WIDTH-1:1] unshifted
  // (sc_table_hash_rules.md sc_idx_hash, PD-17, BP-127).
  // This is a HASH parameter. Changing it rehashes every table and
  // invalidates all stored state and all tuning, so it is not a free
  // knob. It is NOT the in-block position granularity; that is
  // POS_OFFSET_BITS, declared with the FTB parameters below.
  // Held at 2. Under RVA23 the C extension makes PC bit 1
  // significant, so a shift of 2 discards a bit that distinguishes
  // two RVC instructions. Whether 1 predicts better is unmeasured.
  parameter int PC_HASH_SHIFT     =  2;
  // NUM_PRED_SLOTS: 1 = single prediction, 2 = dual (TD#1, BP-128).
  // Elaboration-time parameter; not a runtime signal.
  // Update channel array bp_update_t [NUM_PRED_SLOTS-1:0] is declared
  // at instantiation, not inside bp_update_t.
  // ONE SOURCE (ruled session-078): the value comes from the macro
  // BP_NUM_PRED_SLOTS, 2 when it is not defined. A 1-slot build passes
  // +define+BP_NUM_PRED_SLOTS=1 to Verilator. No module carries a
  // default of its own; every slot count in rtl/ reads this one.
`ifndef BP_NUM_PRED_SLOTS
`define BP_NUM_PRED_SLOTS 2
`endif
  parameter int NUM_PRED_SLOTS    = `BP_NUM_PRED_SLOTS;

  // Elaboration checks on the slot count (BP-128). A constant function
  // that reaches $fatal stops elaboration, which a package cannot do
  // with a generate-scope $error.
  //   - NUM_PRED_SLOTS must be 1 or 2 (ruled session-078).
  //   - BP_EXPECT_PRED_SLOTS, when defined, must equal it. A 1-slot
  //     regression target defines it beside BP_NUM_PRED_SLOTS, so that
  //     target fails to build if the slot macro does not reach the
  //     package and the default of 2 is elaborated instead.
  function automatic int pred_slots_chk(int n, int expect_n);
    if ((n != 1) && (n != 2))
      $fatal(1, "bp_defines_pkg: NUM_PRED_SLOTS %0d is not 1 or 2", n);
    if ((expect_n != 0) && (n != expect_n))
      $fatal(1, "bp_defines_pkg: NUM_PRED_SLOTS %0d, expected %0d", n,
             expect_n);
    return n;
  endfunction
`ifdef BP_EXPECT_PRED_SLOTS
  localparam int PRED_SLOTS_CHK = pred_slots_chk(NUM_PRED_SLOTS,
                                                 `BP_EXPECT_PRED_SLOTS);
`else
  localparam int PRED_SLOTS_CHK = pred_slots_chk(NUM_PRED_SLOTS, 0);
`endif
  // TRX_SLOT_BITS: slot index width for bp_arb_trx_t.
  // Clamped to 1 when NUM_PRED_SLOTS == 1 to prevent a
  // zero-width vector ($clog2(1) == 0 -> [-1:0] is illegal).
  localparam int TRX_SLOT_BITS = (NUM_PRED_SLOTS > 1) ?
                                   $clog2(NUM_PRED_SLOTS) : 1;
  // PRED_CNT_BITS: width of a count of predicted branches, 0 to
  // NUM_PRED_SLOTS inclusive (BP-129): bp_history's num_branches and
  // the cluster's p2 / p3 bundle counts. A derived WIDTH, not a knob.
  // = 2 at two slots, 1 at one.
  localparam int PRED_CNT_BITS = $clog2(NUM_PRED_SLOTS + 1);
  // RB_CORR_BITS: the most bits the corrected history bundle of a
  // rollback carries, at either slot count (BP-130, ruled
  // session-078): at most one not-taken bit, then the redirecting
  // branch's bit. Fixed by that ruling, NOT derived from
  // NUM_PRED_SLOTS. Sizes rollback_tkn / _pbit from ftq_npc through
  // the FTQ, fe_top and the cluster into bp_history.
  // RB_CNT_BITS: width of that bundle's count, 0 to RB_CORR_BITS
  // inclusive: rollback_n, and bp_history's per-entry bundle size,
  // which holds either num_branches or rollback_n. = 2.
  localparam int RB_CORR_BITS = 2;
  localparam int RB_CNT_BITS  = $clog2(RB_CORR_BITS + 1);
  parameter int FTQ_CONF_BITS     = 4;  // confidence field width (TBD)

  // FTQ slot index width: $clog2(64) = 6
  localparam int FTQ_IDX_BITS = $clog2(FTQ_DEPTH);
  // FTQ pointer width: FTQ_IDX_BITS to index the array plus one wrap
  // generation bit, so a full queue and an empty one are
  // distinguishable. = 7. See ftq_decisions.md 5.1.
  // A derived WIDTH, not a knob.
  localparam int FTQ_PTR_BITS = FTQ_IDX_BITS + 1;

  // NUM_RESOLVE_PORTS: backend resolution channels into the FTQ.
  // ftq_backend_interfaces.md 4 fixes it at NUM_PRED_SLOTS, and the
  // reason is DOWNSTREAM CAPACITY, not a known backend width: each
  // predictor's update queue has two write ports serving the two
  // update channels (fe_decisions.md 7.3), so a third resolution in
  // one cycle could not be forwarded. If the backend turns out to
  // have more than two branch units, add a queue in the FTQ; do not
  // widen this and leave the queues at two.
  localparam int NUM_RESOLVE_PORTS = NUM_PRED_SLOTS;

  // ================================================================
  // :Loop predictor parameters:
  // ================================================================
  // Size: 256 entries, 4-way associative (64 sets).
  // Stage: s1 output. Overrides uBTB when trusted.
  parameter int LP_TBL_ENTRIES = 256;
  parameter int LP_TBL_WAYS    = 4;
  parameter int LP_TAG_BITS    = 14;
  parameter int LP_ITR_BITS    = 14; // iteration counter width
  parameter int LP_CNF_BITS    = 2;  // confidence counter width
  parameter int LP_AGE_BITS    = 8;  // age/replacement counter width
  // The minimum trip count (TD#224, PERF-007; accepted by Jeff,
  // session-087; built by BP-155). An exit at a known count equal to
  // past_itr raises cnf only when the count is at least LP_MIN_ITR; an
  // exit at a count below it sets cnf 0. So a branch whose exits are all
  // at count 0 (not taken at its first instance) is never a trusted
  // loop. BP_LP_MIN_ITR overrides it for a test build only: tb_loop_pred
  // runs at 0 to show its LP_MIN_ITR case fails under the old rule.
`ifndef BP_LP_MIN_ITR
`define BP_LP_MIN_ITR 1
`endif
  parameter int LP_MIN_ITR     = `BP_LP_MIN_ITR;

  localparam int LP_N_SETS   = LP_TBL_ENTRIES / LP_TBL_WAYS; // = 64
  localparam int LP_IDX_BITS   = $clog2(LP_N_SETS);           // = 6
  localparam int LP_WAY_BITS   = $clog2(LP_TBL_WAYS);         // = 2
  localparam int LP_CONF_LEVEL = (1 << LP_CNF_BITS) - 1;      // = 3

  // ----------------------------------------------------------------
  // LP arbitration parameters (TBD)
  // ----------------------------------------------------------------
  localparam int LP_PQ_DEPTH       = 0; // TBD
  localparam int LP_UQ_DEPTH       = 0; // TBD
  localparam int LP_UQ_WR_PORTS    = 0; // TBD
  localparam int LP_RESP_BUF_DEPTH = 0; // TBD
  localparam int LP_PRED_CREDITS   = 0; // TBD
  localparam int LP_UPD_CREDITS    = 0; // TBD
  localparam int LP_STARVE_THRESH  = 0; // TBD

  // ================================================================
  // :FTB parameters:
  // ================================================================
  // Single FTB array. One PC indexes one set per cycle; the indexed
  // entry describes the prediction block from ONE start PC (2
  // conditional fields + 1 jump field; BP-140, one entry per start,
  // replacing the 32-byte-region entry of ftb_decisions.md 4.6). Stage:
  // s2 output. Authoritative target for direct branches. See
  // ftb_decisions.md / ftb_interfaces.md.
  //
  // FTB_BLOCK_BYTES (32) is the FTB prediction block. It is distinct
  // from the global FETCH_BLOCK_BYTES (64) fetch width and must not be
  // collapsed with it (ftb_decisions.md 2.3).
  parameter int FTB_ENTRIES     = 2048; // total entries, single array
  parameter int FTB_WAYS        = 4;    // set associativity
  parameter int FTB_BLOCK_BYTES = 32;   // FTB prediction block, 16 instr

  localparam int FTB_SETS        = FTB_ENTRIES / FTB_WAYS; // = 512
  localparam int FTB_IDX_BITS    = $clog2(FTB_SETS);       // = 9
  localparam int FTB_WAY_BITS    = $clog2(FTB_WAYS);       // = 2
  localparam int FTB_OFFSET_BITS = $clog2(FTB_BLOCK_BYTES);// = 5
  localparam int PLRU_BITS       = FTB_WAYS - 1; // tree-PLRU,     = 3
  // In-block instruction position. 2-BYTE granularity: RVA23 mandates
  // the C extension, so a branch may begin at any 2-byte boundary and
  // a 4-byte position could not tell two RVC branches in one aligned
  // word apart. 16 positions per 32-byte block. Since BP-140 it is also
  // the width of a start's halfword offset in its 32-byte region,
  // PC[FTB_OFFSET_BITS-1:1], which the entry identity carries.
  localparam int FTB_BR_POS_BITS = $clog2(FTB_BLOCK_BYTES / 2); // = 4
  // FTB_RTAG_BITS: PINNED at 26, NOT derived from VA_WIDTH. TD#122,
  // ruled session-070 (ftb_decisions.md 4.1, 8), kept at 26 when
  // VA_WIDTH became 59 (session-085). This region tag spans VA[39:14];
  // VA bits VA_WIDTH-1 down to 40 alias. Predictor storage may alias, an
  // architectural address may not (FE-19): an alias is caught by
  // predecode and a wrong target by the mispredict redirect. It was
  // FTB_TAG_BITS until BP-140.
  localparam int FTB_RTAG_BITS   = 26;
  // FTB_TAG_BITS: the stored tag, the region tag VA[39:14] plus the
  // start's halfword offset VA[4:1] (BP-140, PROVISIONAL, ruled by Jeff
  // 2026-10-18: one entry per start PC at 2-byte granularity). With the
  // index below, two starts that differ anywhere in VA[39:1] have
  // different (index, tag) pairs; bits VA_WIDTH-1 down to 40 stay
  // outside (4.1, TD#122).
  localparam int FTB_TAG_BITS    = FTB_RTAG_BITS + FTB_BR_POS_BITS; // 30
  // FTB_SOFF_SHIFT: the index is VA[13:5] XOR (VA[4:1] << FTB_SOFF_SHIFT)
  // (BP-140, PROVISIONAL). The starts of one 32-byte region then index
  // different sets instead of competing for one set's ways, and two
  // starts at different offsets share a set only when their regions
  // differ in VA[13:10], 1 KB or more apart, never in adjacent regions
  // (which a fold into the low index bits would give).
  // Requires FTB_IDX_BITS >= FTB_BR_POS_BITS.
  localparam int FTB_SOFF_SHIFT  = FTB_IDX_BITS - FTB_BR_POS_BITS; // = 5
  // Partial fall-through address (ftb_decisions.md 8.1). Since BP-140
  // the block end as a 2-byte-granular offset from the BLOCK START (it
  // was from the aligned region base, 4.6). An end lies in (start,
  // start + FTB_BLOCK_BYTES + 2], at most 17 positions, so one bit more
  // than a position reaches it. There is no carry bit (5.5). TD#124.
  localparam int PFTADDR_BITS    = FTB_BR_POS_BITS + 1;       // = 5

  // POS_OFFSET_BITS: log2 of the byte size of ONE in-block position
  // slot. Derived, so it can never disagree with the position width:
  // 2**FTB_BR_POS_BITS positions cover 2**FTB_OFFSET_BITS bytes.
  // Used to reduce a byte offset to the stored partial fall-through
  // index and to reconstruct the address from it.
  // This is a GRANULARITY parameter, distinct from PC_HASH_SHIFT.
  //   Resolved here: 5 - 4 = 1, so one position is 2 bytes.
  //   Was 4 bytes until BP-099 widened FTB_BR_POS_BITS 3 -> 4 for the
  //   RVA23 C extension. The subtraction above rescaled on its own,
  //   which is the reason it is written as a subtraction.
  localparam int POS_OFFSET_BITS = FTB_OFFSET_BITS - FTB_BR_POS_BITS;

  // FTQ_PD_WIDTH: predecode slots in one PREDICTION block. Derived
  // from the block size and the RVC instruction granularity: RVA23
  // mandates C, so an instruction may start at any 2-byte boundary.
  // = 32 / 2 = 16. ftq_ifu_interfaces.md 3.
  //
  // It coincides with 2**FTB_BR_POS_BITS at the shipped geometry and
  // the two are DELIBERATELY separate names: this one is derived
  // from the block size and the instruction granularity, that one
  // from the block size and the predictor position granularity. A
  // change to either must be checked against the other.
  localparam int FTQ_PD_WIDTH    = FTB_BLOCK_BYTES / 2;      // = 16
  // FTQ_PD_POS_BITS: width of a predecode position. = 4. Equal to
  // FTB_BR_POS_BITS at the shipped geometry, so the predecode to
  // predictor position conversion is the identity
  // (ftq_ifu_interfaces.md 3, 7 W2).
  localparam int FTQ_PD_POS_BITS = $clog2(FTQ_PD_WIDTH);     // = 4

  // Target displacement / status widths (ftb_decisions.md 4.2, 8)
  parameter int TAR_STAT_BITS    = 2;  // fit / overflow / underflow
  parameter int FTB_BR_TGT_BITS  = 13; // conditional target displ.
  // The FTB jump field holds the full VA displacement (BP-153, rule
  // change for acceptance; it was 21, the J-type reach). It is the
  // target of every jump type, a JALR's included: the fallback when
  // ITTAGE misses (ftb_decisions.md 4.2). A JALR target is anywhere in
  // the VA, and a library call is often more than 2**20 bytes away
  // (web_11: 38,579 of 40,139 committed indirects), so a 21-bit field
  // returned a wrong target for every such JALR (ftb_cntrl wrote its
  // status, jmp_stat, and the lookup did not read it). At VA_WIDTH the
  // displacement reconstructs every target exactly.
  parameter int FTB_JMP_TGT_BITS = VA_WIDTH; // = 59, jump target displ.

  // Confidence counter (ftb_confidence_override_rules.md). conf is a
  // bimodal DIRECTION counter; the MSB is the predicted direction.
  // Fast-path eligibility is the two saturated states only -- there is
  // no suppression threshold (session-053).
  parameter int FTB_CONF_WIDTH = 3;
  // Allocate values: weak in the OBSERVED direction (MSB matches the
  // resolved outcome, unsaturated so a fresh entry cannot fast-path on
  // first use). Invariant IC-FTB-06: TKN unsaturated MSB=1, NTK
  // unsaturated MSB=0.
  localparam logic [FTB_CONF_WIDTH-1:0] FTB_CONF_INIT_TKN = 3'b100;
  localparam logic [FTB_CONF_WIDTH-1:0] FTB_CONF_INIT_NTK = 3'b011;

  // Per-way entry layout. The arithmetic and its resolved values live
  // in ftb_decisions.md 8, the sole home; the terms below are the
  // section 8 terms. Since BP-140 stored positions are start-relative,
  // FTB_BR_POS_BITS (they were FTB_BR_RPOS_BITS, region-relative, 4.6),
  // the tag carries the start offset, and pftAddr is from the start
  // with no carry bit (5.5).
  localparam int FTB_ENTRY_WIDTH =
        1                                                // valid
      + FTB_TAG_BITS                                     // tag
      + 2 * (1 + FTB_BR_POS_BITS + FTB_BR_TGT_BITS
               + TAR_STAT_BITS + FTB_CONF_WIDTH)         // br0 + br1
      + (1 + FTB_BR_POS_BITS + FTB_JMP_TGT_BITS
               + TAR_STAT_BITS + 4)                      // jump
      + PFTADDR_BITS;                                    // pftAddr
  // The jump term's 4 type bits are isCall, isRet, isJalr and, since
  // BP-121 (TD#164, ruled by Jeff), isRvc: the jump is a 16-bit
  // instruction, so its fall-through is the jump PC + 2, else + 4. It
  // read 3.
  // FTB_ENTRY_WIDTH and FTB_SET_WIDTH are the LOGICAL entry/set widths
  // (1 entry-valid + the data bits per way). The data array ftb_array
  // stores only the data bits per way (FTB_RAM_* below); the
  // entry-valid bit lives in ftb_plru (IC-FTB-12).
  localparam int FTB_SET_WIDTH = FTB_WAYS * FTB_ENTRY_WIDTH;

  // ftb_array physical storage widths: the logical entry minus the
  // entry-valid bit relocated to ftb_plru (ftb_interfaces.md 5,
  // IC-FTB-12).
  localparam int FTB_RAM_ENTRY_WIDTH = FTB_ENTRY_WIDTH - 1;
  localparam int FTB_RAM_SET_WIDTH   = FTB_WAYS * FTB_RAM_ENTRY_WIDTH;

  // ----------------------------------------------------------------
  // FTB arbitration parameters (TBD)
  // ----------------------------------------------------------------
  localparam int FTB_PQ_DEPTH       = 0; // TBD
  localparam int FTB_UQ_DEPTH       = 0; // TBD
  localparam int FTB_UQ_WR_PORTS    = 0; // TBD
  localparam int FTB_RESP_BUF_DEPTH = 0; // TBD
  localparam int FTB_PRED_CREDITS   = 0; // TBD
  localparam int FTB_UPD_CREDITS    = 0; // TBD
  localparam int FTB_STARVE_THRESH  = 0; // TBD

  // ================================================================
  // :uBTB parameters:
  // ================================================================
  // Size: 256 entries, 4-way associative.
  // Stage: s1 output. First prediction; no redirect generated.
  //
  // The uBTB entry mirrors the FTB entry: 2 conditional fields + 1
  // jump field + partial fallthrough, describing one block. One
  // lookup supplies both prediction slots.
  //
  // Declared after the FTB section: the widths below derive from the
  // FTB parameters so the two entry formats cannot drift apart.
  parameter int UBTB_ENTRIES     = 256;
  parameter int UBTB_WAYS        = 4;
  // Same block size as the FTB, so a uBTB prediction and an FTB
  // prediction describe the same block and compare directly at the
  // cluster boundary.
  parameter int UBTB_BLOCK_BYTES = FTB_BLOCK_BYTES; // = 32

  localparam int UBTB_SETS     = UBTB_ENTRIES / UBTB_WAYS; // = 64
  localparam int UBTB_IDX_BITS = $clog2(UBTB_SETS);        // = 6
  localparam int UBTB_OFFSET_BITS = $clog2(UBTB_BLOCK_BYTES); // = 5
  // In-block instruction position, 2-byte granularity. Mirrors
  // FTB_BR_POS_BITS; the uBTB entry mirrors the FTB entry. Since BP-140
  // also the width of a start's halfword offset in its region.
  localparam int UBTB_BR_POS_BITS = $clog2(UBTB_BLOCK_BYTES / 2); // 4
  // The uBTB indexes at block granularity with the start's halfword
  // offset folded in, as the FTB does (BP-140, PROVISIONAL), so one
  // entry per start PC within its partial tag:
  //   index = pc[10:5] ^ (pc[4:1] << UBTB_SOFF_SHIFT)
  //   tag   = {pc[30:11], pc[4:1]}
  // UBTB_RTAG_BITS is the region part, the bits immediately above the
  // index (it was UBTB_TAG_BITS until BP-140). Partial-tag aliasing
  // above pc[30] is allowed, as before.
  localparam int UBTB_RTAG_BITS  = 20;                     // pc[30:11]
  localparam int UBTB_TAG_BITS   = UBTB_RTAG_BITS + UBTB_BR_POS_BITS; // 24
  localparam int UBTB_SOFF_SHIFT = UBTB_IDX_BITS - UBTB_BR_POS_BITS;  // 2
  // Stored positions are start-relative, UBTB_BR_POS_BITS, since BP-140
  // (they were region-relative, ftb_decisions.md 4.6).
  // Partial fall-through address, same derivation as PFTADDR_BITS
  // (ftb_decisions.md 8.1): from the block start, no carry bit. TD#124.
  localparam int UBTB_PFTADDR_BITS = UBTB_BR_POS_BITS + 1;      // 5

  // uBTB position slot size, same derivation as POS_OFFSET_BITS.
  localparam int UBTB_POS_OFFSET_BITS =
                             UBTB_OFFSET_BITS - UBTB_BR_POS_BITS; // 1

  // Target displacement widths: the ISA reach of ftb_decisions.md 4.2.
  // TAR_STAT_BITS is shared. The jump field stays at the J-type reach
  // (21) while the FTB's is the full VA since BP-153: the uBTB target is
  // the p1 prediction, which p2 (the FTB or ITTAGE) corrects with a p2
  // redirect, not a mispredict, so a JALR out of reach costs a cycle
  // here, not a flush.
  localparam int UBTB_BR_TGT_BITS  = FTB_BR_TGT_BITS;  // = 13
  localparam int UBTB_JMP_TGT_BITS = 21;               // J-type reach

  // Bimodal direction counter; the MSB is the predicted direction.
  localparam int UBTB_CONF_WIDTH = FTB_CONF_WIDTH; // = 3
  localparam logic [UBTB_CONF_WIDTH-1:0] UBTB_CONF_INIT_TKN = 3'b100;
  localparam logic [UBTB_CONF_WIDTH-1:0] UBTB_CONF_INIT_NTK = 3'b011;

  // Per-way entry layout, mirroring the FTB entry (ftb_decisions.md 8)
  // with the uBTB tag. Stored positions are UBTB_BR_POS_BITS,
  // start-relative (BP-140), and pftAddr has no carry bit.
  localparam int UBTB_ENTRY_WIDTH =
        1                                                // valid
      + UBTB_TAG_BITS                                    // tag
      + 2 * (1 + UBTB_BR_POS_BITS + UBTB_BR_TGT_BITS
               + TAR_STAT_BITS + UBTB_CONF_WIDTH)        // br0 + br1
      + (1 + UBTB_BR_POS_BITS + UBTB_JMP_TGT_BITS
               + TAR_STAT_BITS + 3)                      // jump
      + UBTB_PFTADDR_BITS;                               // pftAddr
  localparam int UBTB_SET_WIDTH = UBTB_WAYS * UBTB_ENTRY_WIDTH;

  // ================================================================
  // :TAGE parameters:
  // ================================================================
  parameter int TAGE_NUM_TABLES = 5;
  //                                        T0   T1   T2   T3   T4
  parameter int TAGE_TBL_BANKS[0:4]   = '{   2,   2,   2,   2,   2 };
  parameter int TAGE_TBL_ENTRIES[0:4] = '{2048,2048,2048,2048,2048 };
  parameter int TAGE_TBL_FH[0:4]      = '{   0,   8,  11,  11,  11 };
  parameter int TAGE_TBL_FH1[0:4]     = '{   0,   8,   8,   8,   8 };
  parameter int TAGE_TBL_FH2[0:4]     = '{   0,   7,   7,   7,   7 };
  parameter int TAGE_TBL_HIST[0:4]    = '{   0,   8,  13,  32, 119 };
  parameter int TAGE_TBL_TAG[0:4]     = '{   0,   8,   8,   8,   8 };
  parameter int TAGE_TBL_CTR[0:4]     = '{   2,   3,   3,   3,   3 };
  parameter int TAGE_TBL_USE[0:4]     = '{   0,   2,   2,   2,   2 };
  parameter int TAGE_TBL_EPC[0:4]     = '{   0,   2,   2,   2,   2 };
  parameter int TAGE_TBL_IDX[0:4]     = '{  11,  11,  11,  11,  11 };

  // TAGE meta field widths (G11 resolved here).
  // Per-table index widths; max of T0-T4 used for TAGE_MAX_AWIDTH.
//  localparam int TAGE_T0_IDX_BITS   = TAGE_TBL_IDX[0];
//  localparam int TAGE_T1_IDX_BITS   = TAGE_TBL_IDX[1];
//  localparam int TAGE_T2_IDX_BITS   = TAGE_TBL_IDX[2];
//  localparam int TAGE_T3_IDX_BITS   = TAGE_TBL_IDX[3];
//  localparam int TAGE_T4_IDX_BITS   = TAGE_TBL_IDX[4];

  localparam int TAGE_MAX_AWIDTH    = 11;
  localparam int TAGE_MAX_TAG_BITS  =  8;
  localparam int TAGE_MAX_DWIDTH    = TAGE_MAX_TAG_BITS;

  // tage_table per-entry max field widths.
  // Used as bus widths on tage_table prediction and update ports.
  // Resolves Known Gap 2 from tage_table_interfaces.md.
  localparam int TAGE_MAX_IDX_WIDTH = 11;
  localparam int TAGE_MAX_TAG_WIDTH = 8;
  localparam int TAGE_MAX_EPC_WIDTH = 2;
  localparam int TAGE_MAX_USE_WIDTH = 2;
  localparam int TAGE_MAX_CTR_WIDTH = 3;
  localparam int TAGE_MAX_VAL_WIDTH = 1;
  localparam int TAGE_MAX_FH  = 11;
  localparam int TAGE_MAX_FH1 = 8;
  localparam int TAGE_MAX_FH2 = 7;

  localparam int TAGE_SRAM_INIT_VALUE = 0;
  // T0 (tage_bim) reset value: 2'b10, weakly taken (TD#103, BP-126).
  // The tagged tables keep TAGE_SRAM_INIT_VALUE. tage.sv drives this
  // value on the T0 init write data; tage_bim's fast init uses it.
  localparam int TAGE_T0_SRAM_INIT_VALUE = 2;
  localparam int TAGE_UAON_THRES      = 8; // UAON threshold value
  localparam int TAGE_UAON_WIDTH      = 4;
  localparam int TAGE_TBL_SEL_WIDTH   = $clog2(TAGE_NUM_TABLES); // = 3

  // ----------------------------------------------------------------
  // TAGE arbitration parameters
  // ----------------------------------------------------------------
  localparam int TAGE_PQ_DEPTH       = 8;
  localparam int TAGE_UQ_DEPTH       = 8;
  localparam int TAGE_UQ_WR_PORTS    = NUM_PRED_SLOTS; // one per slot
  localparam int TAGE_RESP_BUF_DEPTH = 2;
  localparam int TAGE_PRED_CREDITS   = 4;
  localparam int TAGE_UPD_CREDITS    = 1;
  localparam int TAGE_STARVE_THRESH  = 8;

  // ================================================================
  // :SC parameters:
  // ================================================================
  // SC (Statistical Corrector) parameters
  // ----------------------------------------------------------------
  // Stage: s3 output. Corrects TAGE when systematically biased.
  // Threshold: fixed at design time (TBD, not CSR-configurable).

  //SC_NUM_ALL_TBLS was removed, this is kept for reference
  //parameter int SC_NUM_ALL_TBLS = 5;

  parameter int SC_NUM_TABLES   = 5;
  //                                      ST0   ST1  ST2  ST3  ST4
  parameter int SC_TBL_BANKS[0:4]      = '{  2,   2,   2,   2,   2 };
  parameter int SC_TBL_ENTRIES[0:4]    = '{512, 512, 512, 512,1024 };
  // SC_TBL_FH: the FOLD WIDTH of ST1-ST3, the index width SC_TBL_IDX
  // (BP-141, ruled by Jeff). SC_TBL_HIST: the history length folded
  // into it. Until BP-141 SC_TBL_FH equalled SC_TBL_HIST, so each fold
  // was as wide as its history and the 9-bit index cast kept history
  // offsets 1-9 of ST2 and ST3 alike.
  parameter int SC_TBL_FH[0:4]         = '{  0,   9,   9,   9,   0 };
  parameter int SC_TBL_HIST[0:4]       = '{  0,   4,  16,  64,   0 };
  parameter int SC_TBL_TAG[0:4]        = '{  0,   0,   0,   0,   0 };
  parameter int SC_TBL_CTR[0:4]        = '{  6,   6,   6,   6,   6 };
  parameter int SC_TBL_USE[0:4]        = '{  0,   0,   0,   0,   0 };
  parameter int SC_TBL_EPC[0:4]        = '{  0,   0,   0,   0,   0 };
  parameter int SC_TBL_IDX[0:4]        = '{  9,   9,   9,   9,  10 };

  localparam int SC_MAX_IDX_WIDTH = 10;
  localparam int SC_MAX_TAG_WIDTH =  0;
  localparam int SC_MAX_EPC_WIDTH =  0;
  localparam int SC_MAX_USE_WIDTH =  0;
  localparam int SC_MAX_CTR_WIDTH =  6;
  localparam int SC_MAX_VAL_WIDTH =  0;
  localparam int SC_MAX_FH        =  9; // max of SC_TBL_FH (BP-141; 64)
  localparam int SC_MAX_FH1       =  0;
  localparam int SC_MAX_FH2       =  0;

  localparam int SC_SRAM_INIT_VALUE = 0;
  localparam int SC_TBL_SEL_WIDTH   = $clog2(SC_NUM_TABLES);

  localparam int SC_LSUM_BITS = 10;

  localparam int SC_CTR_MAX      =  31;
  localparam int SC_CTR_MIN      = -32;

  localparam int SC_THRSH_BITS   =  10;
  localparam int SC_THRSH_MIN    =   1;
  localparam int SC_THRSH_MID    =  10;
  localparam int SC_THRSH_MAX    = 512;

  localparam int SC_TC_BITS      =  7;
  localparam int SC_CHOOSER_BITS =  6;

  localparam int SC_CHOOSER_MAX  =  31;
  localparam int SC_CHOOSER_MIN  = -32;

  parameter int SC_MAX_DATA_WIDTH = SC_MAX_CTR_WIDTH; 
  // ----------------------------------------------------------------
  // SC arbitration parameters
  // ----------------------------------------------------------------
  localparam int SC_PQ_DEPTH       = 0; //not used
  localparam int SC_UQ_DEPTH       = 8;
  localparam int SC_UQ_WR_PORTS    = NUM_PRED_SLOTS; // one per slot
  localparam int SC_RESP_BUF_DEPTH = 2;
  localparam int SC_PRED_CREDITS   = 4;
  localparam int SC_UPD_CREDITS    = 1;
  localparam int SC_STARVE_THRESH  = 8;

  // ================================================================
  // :ITTAGE parameters:
  // ================================================================
  parameter int IT_NUM_TABLES = 6;
  //                                        -  IT1  IT2  IT3  IT4  IT5
  parameter int IT_TBL_BANKS[0:5]      = '{ 0,   2,   2,   2,   2,   2 };
  parameter int IT_TBL_ENTRIES[0:5]    = '{ 0, 256, 256, 512, 512, 512 };
  parameter int IT_TBL_FH[0:5]         = '{ 0,   4,   8,   9,   9,   9 };
  parameter int IT_TBL_FH1[0:5]        = '{ 0,   4,   8,   9,   9,   9 };
  parameter int IT_TBL_FH2[0:5]        = '{ 0,   4,   8,   8,   8,   8 };
  parameter int IT_TBL_HIST[0:5]       = '{ 0,   4,   8,  13,  16,  32 };
  parameter int IT_TBL_TAG[0:5]        = '{ 0,   8,   8,   9,   9,  11 };
  parameter int IT_TBL_CTR[0:5]        = '{ 0,   3,   3,   3,   3,   3 };
  parameter int IT_TBL_USE[0:5]        = '{ 0,   2,   2,   2,   2,   2 };
  parameter int IT_TBL_EPC[0:5]        = '{ 0,   2,   2,   2,   2,   2 };
  parameter int IT_TBL_IDX[0:5]        = '{ 0,   8,   8,   9,   9,   9 };
  // IT_TBL_TGT_WIDTH (all 40) was removed by BP-145: no module read it.
  // Every table stores IT_MAX_TGT_WIDTH target bits.

  localparam int IT_MAX_IDX_WIDTH = 9;
  localparam int IT_MAX_TAG_WIDTH = 11;
  localparam int IT_MAX_EPC_WIDTH = 2;
  localparam int IT_MAX_USE_WIDTH = 2;
  localparam int IT_MAX_CTR_WIDTH = 3;
  localparam int IT_MAX_VAL_WIDTH = 1;
  // IT_MAX_TGT_WIDTH: VA_WIDTH - 1, holds VA[VA_WIDTH-1:1], the full
  // fetch address (fe_decisions.md FE-19, session-085; TD#132,
  // ittage_table_entry_formats.md TGT field). Bit 0 is always zero at
  // 2-byte granularity and is not stored. Reconstruction is
  // ftq_bpu_interfaces.md 5.2: {stored, 1'b0}. No bit is inferred:
  // there is no sign or zero extension anywhere in the path. It was the
  // literal 40 until BP-145, correct only at VA_WIDTH 41.
  localparam int IT_MAX_TGT_WIDTH = VA_WIDTH - 1;
  localparam int IT_MAX_FH        = 9;
  localparam int IT_MAX_FH1       = 9;
  localparam int IT_MAX_FH2       = 8;

  localparam int IT_SRAM_INIT_VALUE = 0;
  localparam int IT_UAON_THRES      = 8; // UAON threshold value
  localparam int IT_UAON_WIDTH      = 4;
  localparam int IT_TBL_SEL_WIDTH   = $clog2(IT_NUM_TABLES);

  // ----------------------------------------------------------------
  // ITTAGE arbitration parameters (TBD)
  // ----------------------------------------------------------------
  localparam int ITTAGE_PQ_DEPTH       = 4;
  localparam int ITTAGE_UQ_DEPTH       = 2;
  localparam int ITTAGE_UQ_WR_PORTS    = NUM_PRED_SLOTS; // one per slot
  localparam int ITTAGE_RESP_BUF_DEPTH = 2;
  localparam int ITTAGE_PRED_CREDITS   = 2;
  localparam int ITTAGE_UPD_CREDITS    = 1;
  localparam int ITTAGE_STARVE_THRESH  = 2;


  // ============================================================
  // :RAS parameters:
  // ============================================================
  // Dual-stack RAS. Static partition: 16 speculative entries,
  // 64 commit entries. The speculative stack is circular with a
  // next-on-stack link per entry (BP-120, TD#159, ras_decisions.md
  // 3.2); the commit stack is a plain circular stack. It read "Simple
  // circular buffer. No linked list" until BP-141 (TD#195).
  // BP-153 (RAS-4, for acceptance): 64 commit entries, 32 before. With
  // A1 the fallback reads committed frames at any depth the commit stack
  // holds, so its capacity bounds the call depth the RAS predicts: in the
  // 25 classified runs, every return of the causes depth (10) and
  // pop_empty (1) was in a recursion more than 32 frames deep (web_11),
  // and 64 entries remove them.
  // 16 speculative entries. BP-153 built 32 (RC11), REJECTED session-086
  // (Jeff) and reverted by BP-154: 32 doubles the B1 link-kill
  // comparators of every allocation and widens the restore path, for 5
  // returns over the 25 classified runs. The allocator only advances
  // (TOSW is monotonic, PU1), so a call's entry is reused after
  // RAS_SPEC_ENTRIES - 1 younger allocations, popped or not: at 16 the
  // allocator laps an uncommitted call's entry (causes wrap and
  // fb_uncommitted, BP-151). RAS_PTR_BITS 4, RAS_TAG_BITS 4.
  // See planning/arch/ras_decisions.md section 3.
  parameter int RAS_SPEC_ENTRIES    = 16;
  parameter int RAS_COMMIT_ENTRIES  = 64;
  parameter int RAS_RCTR_WIDTH      = 4;
  parameter int RAS_ADDR_WIDTH      = VA_WIDTH;

  // ================================================================
  // :L1I interface parameters:
  // ================================================================
  // The IFU side of the L1I core and maintenance ports. TD#122 /
  // TD-IF-1, ruled session-074. Values and names are
  // l1i_ifu_interfaces.md 3 and 3.1; the maintenance encoding is
  // 11.2. Declared ahead of the ITLB / MMU section because PPN_WIDTH
  // there is derived from PA_WIDTH.
  //
  // The generated L1I declares the same quantities in l1i_pkg under
  // cachegen's names (L1iPaBits, L1iLineBytes, ...). l1i_param_chk
  // compares the two at elaboration; a change here must be matched in
  // the pacino copy's l1i_pkg (rtl/core/frontend/icache) or that check
  // fails. cachegen's own configuration is TD#199.
  // PA_WIDTH is 48, ruled session-085 (IF-1, L1I-20); it was 36 until
  // BP-147.
  parameter  int   PA_WIDTH        = 48;   // IF-1, L1I-4
  parameter  int   L1I_LINE_BYTES  = 64;   // L1I-9
  localparam int   L1I_LINE_BITS   = L1I_LINE_BYTES * 8;  // = 512
  localparam int   L1I_OFFSET_BITS = $clog2(L1I_LINE_BYTES); // = 6
  parameter  int   MAX_OUTSTANDING = 16;   // L1I-10, IF-6
  localparam int   REQ_ID_BITS     = $clog2(MAX_OUTSTANDING); // = 4
  // cmt_ifu_maint_op encoding. No l1i_pkg counterpart: the L1I's
  // maintenance port (BP-123) takes an inv_all bit, which the IFU
  // derives from this encoding.
  localparam logic MAINT_FENCE_I   = 1'b0; // l1i_ifu_interfaces 11.2
  localparam logic MAINT_CBO_INVAL = 1'b1; // l1i_ifu_interfaces 11.2

  // ================================================================
  // :ITLB / MMU widths:
  // ================================================================
  // Declared by no package until TD#122. Values ruled session-073;
  // the source of each is l1i_ifu_interfaces.md 3.1. The ITLB port
  // declarations using them are itlb_ifu_interfaces.md 2 and
  // itlb_l2tlb_interfaces.md 2.
  // GPA_WIDTH: the widest guest physical address that translates under
  // some hgatp mode (MMU-20). A root parameter, like VA_WIDTH: with V=1
  // and vsatp.MODE=Bare the fetch PC is the GPA, so the two are equal
  // (FE-19); the walker checks GPA_WIDTH >= VA_WIDTH at elaboration.
  parameter int GPA_WIDTH   = 59; // MMU-20, Sv57x4; was 41 until BP-145
  // PTE_PPN_WIDTH: the PPN field of a PTE, bits 53:10, the same in every
  // mode (privileged specification, Sv39 to Sv57). ARCHITECTURAL.
  localparam int PTE_PPN_WIDTH = 44;
  // The FAULTING guest physical address, MMU-23 (BP-124, session-085):
  // the wider of two sources. A VS-stage PTE holds a PTE_PPN_WIDTH PPN,
  // so a walk can form a 56-bit GPA that faults under a narrower hgatp
  // mode; and with vsatp.MODE=Bare the GPA is the fetch PC, GPA_WIDTH
  // bits. Shtvala needs it whole. Only the faulting GPA is this wide;
  // an address that translates is GPA_WIDTH. It was the literal 56
  // until BP-145.
  localparam int FAULT_GPA_PTE = PTE_PPN_WIDTH + 12;          // = 56
  parameter int FAULT_GPA_WIDTH = (GPA_WIDTH > FAULT_GPA_PTE) ?
                                  GPA_WIDTH : FAULT_GPA_PTE;  // MMU-23
  // GVPN_WIDTH (29) and VPN_WIDTH (27) were removed by BP-145: no module
  // read them. A VPN port is [VA_WIDTH-13:0] (IT-16, IL-1a).
  parameter int PPN_WIDTH   = PA_WIDTH - 12; // the supervisor PPN

  // ARCHITECTURAL BOUNDS OF THE MODES (BP-145, BP-146, session-085).
  // These are NOT implementation widths and are NOT derived from VA_WIDTH
  // or GPA_WIDTH; they keep their values when those change. The ITLB
  // checks a fetch address against the sign bit of the current satp or
  // vsatp mode (itlb_decisions.md ITLB-18; BP-148). The walker bounds a
  // GPA by the hgatp mode's width (mmu_decisions.md MMU-20, MMU-28,
  // MMU-32; BP-146).
  //   SV39_SIGN_BIT     an Sv39 address is canonical when bits
  //                     VA_WIDTH-1 down to 38 are all equal (ITLB-18)
  //   SV48_SIGN_BIT     an Sv48 address, bits VA_WIDTH-1 down to 47
  //   SV57_SIGN_BIT     an Sv57 address, bits VA_WIDTH-1 down to 56
  //   SV39X4_GPA_WIDTH  an Sv39x4 G-stage translates a GPA of 41 bits,
  //   SV48X4_GPA_WIDTH  Sv48x4 one of 50 bits and Sv57x4 one of 59 bits:
  //   SV57X4_GPA_WIDTH  12 offset bits, nine VPN bits per level and two
  //                     more at the x4 root. A bit set at or above the
  //                     width is a guest-page fault, cause 20 (MMU-20,
  //                     MMU-28)
  localparam int SV39_SIGN_BIT    = 38;
  localparam int SV48_SIGN_BIT    = 47;   // BP-148
  localparam int SV57_SIGN_BIT    = 56;   // BP-148
  localparam int SV39X4_GPA_WIDTH = 41;
  localparam int SV48X4_GPA_WIDTH = 50;
  localparam int SV57X4_GPA_WIDTH = 59;
  parameter int ASID_WIDTH  = 16; // ITLB-7, the Sv39 maximum
  parameter int VMID_WIDTH  = 14; // ITLB-7, the Sv39x4 maximum
  parameter int PERM_WIDTH  =  8; // PTE low byte, V R W X U G A D
  parameter int CAUSE_WIDTH =  5; // exception codes 0-31; IT-6 cause 20
  parameter int PMA_WIDTH   =  4; // one bit per MMU-13 attribute

  // RAS_PTR_BITS: $clog2(16) = 4
  localparam int RAS_PTR_BITS = $clog2(RAS_SPEC_ENTRIES);
  // RAS_COMMIT_PTR_BITS: $clog2(64) = 6
  localparam int RAS_COMMIT_PTR_BITS = $clog2(RAS_COMMIT_ENTRIES);
  // RAS_DEPTH_BITS (BP-152, A1): the width of the speculative call
  // depth (in the snapshot) and of the last committed block's copy of
  // it. Only their difference is read, the count of committed frames
  // the younger blocks have popped, so both wrap freely. That
  // difference is bounded by the blocks not yet committed to the RAS,
  // at most FTQ_DEPTH, each one RAS operation (FE-11), so it lies in
  // -FTQ_DEPTH .. +FTQ_DEPTH: $clog2(64) + 2 = 8 bits, signed.
  localparam int RAS_DEPTH_BITS = $clog2(FTQ_DEPTH) + 2;
  // RAS_TAG_BITS (BP-152, B1): the allocation generation of a
  // speculative entry, carried by a snapshot for the entry at its TOSR.
  // A snapshot lives while its block is in the FTQ, so at most
  // FTQ_DEPTH younger allocations run TOSW past it, and its entry is
  // reallocated at most once per lap of RAS_SPEC_ENTRIES - 1 slots:
  // 64 / 15 + 1 = 5 times. The tag must not wrap within that:
  // $clog2(5) + 1 = 4 bits (16 values).
  localparam int RAS_TAG_BITS =
    $clog2(FTQ_DEPTH / (RAS_SPEC_ENTRIES - 1) + 1) + 1;
  // The snapshot's pop record (BP-153, RAS-4, TD#207): how the block's
  // pop changed the stack, so a restore that shows the pop off the path
  // can undo it from the post-op snapshot (bp_ras_snapshot_t pmode,
  // ptosr, ptag; ras.sv restore_scan). One pop per block (FE-11).
  //   NONE   the block made no pop (or the snapshot is a p1 one).
  //   LINK   the pop followed the link from ptosr; the undo restores
  //          TOSR to ptosr unless its generation moved (B1).
  //   DEC    the pop decremented the count at ptosr, TOSR held; the
  //          undo increments it back.
  //   EMPTY  the pop read the commit-stack fallback; the undo is the
  //          depth alone.
  // Every undo adds one to the depth (A1).
  localparam int          RAS_PMODE_BITS = 2;
  localparam logic [1:0]  RAS_POP_NONE   = 2'd0;
  localparam logic [1:0]  RAS_POP_LINK   = 2'd1;
  localparam logic [1:0]  RAS_POP_DEC    = 2'd2;
  localparam logic [1:0]  RAS_POP_EMPTY  = 2'd3;

endpackage : bp_defines_pkg

`endif // BP_DEFINES_PKG_SV

