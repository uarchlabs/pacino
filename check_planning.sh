#!/usr/bin/env bash
# Compare planning files against the delivered versions.
# Baseline: session-071, except the files updated in session-073
# (ftb_decisions.md, ftb_interfaces.md, ubtb_interfaces.md,
# ftq_bpu_interfaces.md, ftq_entry_formats.md,
# ittage_table_entry_formats.md, ftq_backend_interfaces.md)
# and the files updated in session-074 (PROJECT_CORE.md,
# PROJECT_STATUS.md, CLAUDE.md, dcd_decisions.md,
# cachegen_decisions.md (new), l1i_ifu_interfaces.md,
# fe_decisions.md, icache_decisions.md, ifu_decisions.md,
# ibuf_decisions.md, ftq_ifu_interfaces.md, itlb_ifu_interfaces.md,
# ftq_decisions.md, mmu_decisions.md,
# ifu_ibuf_interfaces.md), and the files updated in session-075
# (PROJECT_STATUS.md, ftq_decisions.md, ftq_entry_formats.md,
# ftq_ifu_interfaces.md, ifu_decisions.md, ifu_ibuf_interfaces.md,
# itlb_ifu_interfaces.md, ftq_bpu_interfaces.md, dcd_decisions.md,
# ibuf_decisions.md, itlb_decisions.md, mmu_decisions.md,
# fe_decisions.md, itlb_l2tlb_interfaces.md, ftq_backend_interfaces.md,
# bp_arb_spec.md, ftb_decisions.md, ras_decisions.md,
# ras_interfaces.md, ubtb_interfaces.md, ftb_interfaces.md), and the
# files updated in session-076 (PROJECT_STATUS.md, bp_arb_spec.md,
# bp_cluster.md, bp_history_decisions.md, bp_history_interfaces.md,
# fe_decisions.md,
# ftb_confidence_override_rules.md, ftb_decisions.md,
# ftb_interfaces.md, ftq_backend_interfaces.md,
# ftq_bpu_interfaces.md, ftq_decisions.md, ftq_entry_formats.md,
# ittage_interfaces.md, loop_pred_interfaces.md, ras_decisions.md,
# ras_interfaces.md, sc_interfaces.md, tage_interfaces.md,
# ubtb_interfaces.md, cachegen_decisions.md, icache_decisions.md,
# ifu_decisions.md, mmu_decisions.md, itlb_ifu_interfaces.md,
# l1i_ifu_interfaces.md), and the files updated in session-077
# (PROJECT_STATUS.md, PROJECT_CORE.md, mmu_decisions.md,
# itlb_decisions.md, ifu_decisions.md, dcd_decisions.md,
# fe_decisions.md, itlb_l2tlb_interfaces.md, itlb_ifu_interfaces.md,
# ifu_ibuf_interfaces.md, ptw_mem_interfaces.md (new)), and the
# files updated in session-077 after BP-123 (PROJECT_STATUS.md,
# dcd_decisions.md, mmu_decisions.md, itlb_decisions.md,
# ifu_decisions.md, icache_decisions.md, cachegen_decisions.md,
# fe_decisions.md, itlb_l2tlb_interfaces.md, itlb_ifu_interfaces.md,
# ifu_ibuf_interfaces.md, l1i_ifu_interfaces.md,
# ftq_ifu_interfaces.md, ftq_decisions.md), and the files updated in
# session-077 after BP-124 (PROJECT_STATUS.md, dcd_decisions.md,
# mmu_decisions.md, itlb_decisions.md, ifu_decisions.md,
# itlb_l2tlb_interfaces.md, itlb_ifu_interfaces.md,
# ifu_ibuf_interfaces.md, ftq_ifu_interfaces.md, ftq_decisions.md), and
# the files updated in session-077 after BP-125 (PROJECT_STATUS.md,
# dcd_decisions.md, ifu_decisions.md, ifu_ibuf_interfaces.md,
# icache_decisions.md, l1i_ifu_interfaces.md, cachegen_decisions.md,
# ftq_decisions.md, ftq_ifu_interfaces.md), and the file updated when
# BP-126 was written and after it ran (PROJECT_STATUS.md), and the
# files updated in session-077 after BP-126 (PROJECT_STATUS.md,
# tage_cntrl_decisions.md, tage_cntrl_ctr_update_rules.md,
# sram_init.md, ras_decisions.md, ras_interfaces.md,
# ftq_bpu_interfaces.md, bpu_port_inventory.md, bp_arb_spec.md,
# sc_interfaces.md, bp_history_interfaces.md, ftb_interfaces.md,
# tage_coverage_plan.md), and the files updated when BP-127 was
# written (PROJECT_STATUS.md, sc_table_hash_rules.md,
# sc_table_interfaces.md, bp_history_interfaces.md,
# tage_coverage_plan.md), and the files updated after BP-127
# (PROJECT_STATUS.md, sc_tb_decisions.md, sc_table_hash_rules.md),
# and the files updated in session-078 (PROJECT_STATUS.md,
# tage_table_interfaces.md), and the files updated in session-078
# after BP-130 (PROJECT_STATUS.md, bp_history_interfaces.md,
# bp_history_decisions.md, ftq_bpu_interfaces.md), and the files
# updated after BP-131 (PROJECT_STATUS.md, ftb_decisions.md,
# ubtb_interfaces.md), and the files updated after BP-132
# (PROJECT_STATUS.md, tage_interfaces.md, ittage_interfaces.md,
# bp_arb_spec.md), and the file updated in session-079
# (PROJECT_STATUS.md), and the files updated in session-079 after
# BP-134 (PROJECT_STATUS.md, tage_cntrl_ctr_update_rules.md,
# tage_cntrl_decisions.md, tage_interfaces.md, ras_decisions.md,
# ras_interfaces.md, sc_decisions.md, sc_interfaces.md,
# ubtb_interfaces.md, ras_theory_of_operation.md (new, location MISC)),
# and the file added in session-079 for TD#178 (csr_decisions.md),
# and the files updated in session-079 after SYS-001
# (PROJECT_STATUS.md, csr_decisions.md, mmu_decisions.md,
# l1i_ifu_interfaces.md, ras_theory_of_operation.md), and the files
# updated in session-080 after SYS-002 (PROJECT_STATUS.md,
# csr_decisions.md), and the files updated in session-080 after
# BP-135 (PROJECT_STATUS.md, ittage_table_interfaces.md,
# tage_table_interfaces.md, tage_cntrl_ctr_update_rules.md,
# bp_arb_spec.md), and the files updated in session-080 after BP-136
# (PROJECT_STATUS.md, tage_cntrl_uaon_update_rules.md,
# tage_cntrl_use_update_rules.md), and the files updated in session-080
# for the showcase (PROJECT_STATUS.md, PROJECT_CORE.md,
# fe_demo_scenarios.md (new, location SHOW), fe_trace_decisions.md
# (new, location OBSV), fe_demo_tb_decisions.md (new, location TEST)).
# Updated for the files changed in session-080 after DOC-001
# (PROJECT_STATUS.md, fe_demo_scenarios.md, fe_demo_tb_decisions.md).
# Updated for the files changed in session-080 after BP-137
# (PROJECT_STATUS.md, tage_interfaces.md, ittage_interfaces.md,
# sc_interfaces.md, ftq_bpu_interfaces.md, ftq_decisions.md,
# fe_demo_scenarios.md).
# Updated for the files changed in session-080 when DOC-002 was
# written (PROJECT_STATUS.md, fe_demo_tb_decisions.md,
# fe_demo_scenarios.md).
# Updated for the files changed in session-080 after DOC-002
# (PROJECT_STATUS.md, fe_demo_tb_decisions.md, fe_demo_scenarios.md,
# ftq_bpu_interfaces.md, fe_decisions.md).
# Updated for the files changed in session-080 when DOC-003 was
# written (PROJECT_STATUS.md, itlb_l2tlb_interfaces.md,
# fe_demo_scenarios.md, fe_demo_tb_decisions.md).
# Updated for the files changed in session-080 after DOC-003
# (PROJECT_STATUS.md, fe_demo_tb_decisions.md, fe_demo_scenarios.md).
# Updated for TD#186, session-080 (PROJECT_STATUS.md).
# Updated for TD#187 and TD#188, session-080 (PROJECT_STATUS.md,
# fe_demo_tb_decisions.md).
# Updated for SURFER_LOG, session-080 (PROJECT_STATUS.md,
# fe_demo_tb_decisions.md).
# Updated when GTKWave was dropped and DOC-004 written, session-080
# (PROJECT_STATUS.md, fe_demo_tb_decisions.md).
# Updated after DOC-004, session-080 (PROJECT_STATUS.md,
# fe_demo_tb_decisions.md).
# Updated when DOC-005 was written, session-080 (PROJECT_STATUS.md,
# fe_demo_tb_decisions.md).
# Updated after DOC-005, session-080 (PROJECT_STATUS.md).
# Updated for the record corrections, session-081
# (PROJECT_STATUS.md, PROJECT_CORE.md), and when BP-138 was written.
# ittage_cntrl_uaon_update_rules.md added, session-081; it was on
# disk and unchecked.
# Updated after BP-138, session-081 (PROJECT_STATUS.md,
# ras_decisions.md, ras_interfaces.md, ras_theory_of_operation.md,
# fe_decisions.md, ftb_decisions.md, ftb_interfaces.md,
# ftq_bpu_interfaces.md).
# Updated after DOC-006, session-081 (PROJECT_STATUS.md,
# fe_demo_tb_decisions.md, fe_demo_scenarios.md).
# Updated after BP-139, session-081 (PROJECT_STATUS.md,
# ftb_decisions.md, fe_decisions.md, ftq_bpu_interfaces.md,
# ftb_interfaces.md, ftq_entry_formats.md).
# Updated after BP-140, session-081 (PROJECT_STATUS.md,
# ftb_decisions.md, fe_decisions.md, ftb_interfaces.md,
# ubtb_interfaces.md, ras_decisions.md, ras_interfaces.md).
# Updated after DOC-007, session-081 (PROJECT_STATUS.md,
# fe_demo_scenarios.md, fe_demo_tb_decisions.md, fe_decisions.md).
# Updated 2026-10-28, interactive session on branch install_scripts, by
# the IA with Jeff's authorization (PROJECT_CORE.md, PROJECT_STATUS.md,
# fe_demo_tb_decisions.md), and for CLAUDE.md as Jeff committed it on
# 2026-10-23 (the American English spelling rule), and for
# mmu_decisions.md and pacino_cache.md as Jeff committed them on
# 2026-10-24 (MMU-U7/U8 wording; L1I mshrs 16, mshr_targets 4).
# Updated in session-082 when DOC-008 and DOC-009 were written
# (PROJECT_STATUS.md, PROJECT_CORE.md, CLAUDE.md,
# fe_demo_tb_decisions.md, showcase_release_decisions.md (new,
# location SHOW)).
# Updated after DOC-008, session-082 (PROJECT_STATUS.md, CLAUDE.md,
# showcase_release_decisions.md), and for the /cntx header fields
# (CLAUDE.md, PROJECT_STATUS.md).
# Updated after DOC-009, session-082 (PROJECT_STATUS.md,
# fe_demo_tb_decisions.md, new_user_decisions.md), and for the
# run-from-root rule (CLAUDE.md, PROJECT_STATUS.md).
# Updated after DOC-010, session-082 (PROJECT_STATUS.md,
# showcase_release_decisions.md), and for the Write-tool rule
# (CLAUDE.md). Updated for the record corrections, session-082
# (PROJECT_STATUS.md, PROJECT_CORE.md). Updated after DOC-011,
# session-082 (PROJECT_STATUS.md, ras_decisions.md, ras_interfaces.md,
# bp_arb_spec.md, and ras_theory_of_operation.md as DOC-011 wrote it).
# Updated in session-083 (PROJECT_STATUS.md, fe_demo_tb_decisions.md,
# fe_demo_scenarios.md, showcase_release_decisions.md), and for
# CLAUDE.md as Jeff edited it (tables exempt from 80 columns). Updated
# after DOC-012, session-083 (PROJECT_STATUS.md, fe_demo_tb_decisions.md,
# fe_demo_scenarios.md). Updated for the working specifications,
# session-083 (PROJECT_STATUS.md, showcase_release_decisions.md).
# Updated after DOC-013, session-083 (PROJECT_STATUS.md,
# showcase_release_decisions.md), for CLAUDE.md as Jeff edited it (the
# Firefox snap folder), and with status_decisions.md as Jeff added it.
# Updated when DOC-014 was written, session-083 (PROJECT_STATUS.md,
# showcase_release_decisions.md), and for PROJECT_CORE.md, the installed
# copy brought to the session-082 status line correction. -v added,
# session-083 (Jeff): without it only mismatches are listed.
# Updated after DOC-014 and when DOC-015 was written, session-083
# (PROJECT_STATUS.md, showcase_release_decisions.md). Updated after
# DOC-015, session-083 (PROJECT_STATUS.md). Updated when DOC-015 was
# assessed, session-084 (PROJECT_STATUS.md,
# showcase_release_decisions.md), and for CLAUDE.md as Jeff edited it
# after DOC-015 (the Commands section). Updated session-084 for
# performance analysis (PROJECT_STATUS.md, PROJECT_CORE.md,
# perf_decisions.md (new, location PERF)), and for
# pacino_features.md (new, location ARCH).
# Updated after PERF-001 and DOC-016, session-084 (PROJECT_STATUS.md,
# perf_decisions.md, pacino_features.md), and for the move of
# scan_traces.py to tools/ (PROJECT_CORE.md, perf_decisions.md).
# Updated after BP-141, session-084, for TD#194 option A and the RAS
# rules (ras_decisions.md, ras_interfaces.md, ftq_entry_formats.md);
# after BP-142 for the held-entry rule (ras_decisions.md); and for
# the planning text of BP-141 and BP-142 (session-084, 2026-11-11).
# Updated in session-085 for BP-143 and BP-144 (PROJECT_STATUS.md,
# ras_decisions.md) and the record corrections (PROJECT_STATUS.md,
# PROJECT_CORE.md, CLAUDE.md).
# Updated in session-085 for the paging-mode rulings and BP-145
# (PROJECT_STATUS.md, PROJECT_CORE.md, mmu_decisions.md,
# itlb_decisions.md, csr_decisions.md, fe_decisions.md,
# pacino_features.md, itlb_ifu_interfaces.md,
# itlb_l2tlb_interfaces.md, ptw_mem_interfaces.md, perf_decisions.md).
# Updated after BP-145, session-085, for the one-statement-per-value
# rework and FDT-2a (CLAUDE.md, PROJECT_STATUS.md, bp_cluster.md,
# csr_decisions.md, dcd_decisions.md, fe_decisions.md,
# ftb_decisions.md, ftq_decisions.md, ftq_entry_formats.md,
# ifu_decisions.md, itlb_decisions.md, ittage_table_entry_formats.md,
# mmu_decisions.md, ras_decisions.md, sc_table_hash_rules.md,
# ftb_interfaces.md, ftq_bpu_interfaces.md, ifu_ibuf_interfaces.md,
# itlb_ifu_interfaces.md, itlb_l2tlb_interfaces.md,
# ittage_interfaces.md, ittage_table_interfaces.md,
# l1i_ifu_interfaces.md, ras_interfaces.md, perf_decisions.md,
# fe_demo_tb_decisions.md).
# Updated when BP-146 was written, session-085 (PROJECT_STATUS.md,
# PROJECT_CORE.md).
# Updated after BP-146, session-085, and for debug_support
# (PROJECT_STATUS.md, csr_decisions.md, mmu_decisions.md,
# itlb_l2tlb_interfaces.md).
# Updated in session-085 for PA_WIDTH 48, PF-17 and the regression
# modes (PROJECT_CORE.md, PROJECT_STATUS.md, icache_decisions.md,
# mmu_decisions.md, l1i_ifu_interfaces.md, perf_decisions.md).
# Updated when BP-147 was written, session-085 (PROJECT_STATUS.md).
# Updated after BP-147, session-085 (PROJECT_STATUS.md,
# l1i_ifu_interfaces.md, icache_decisions.md, mmu_decisions.md).
# Updated when BP-148 was written, session-085 (PROJECT_STATUS.md).
# Updated after BP-148, session-085 (PROJECT_STATUS.md,
# itlb_decisions.md, itlb_l2tlb_interfaces.md, mmu_decisions.md).
# Updated when TOOLS-007 was written, session-085 (PROJECT_STATUS.md).
# Updated after TOOLS-007, session-085 (PROJECT_STATUS.md).
# Updated when BP-149 was written, session-085 (PROJECT_STATUS.md,
# PROJECT_CORE.md, perf_decisions.md).
# Updated after BP-149, session-085 (PROJECT_STATUS.md, PROJECT_CORE.md,
# perf_decisions.md, mmu_decisions.md).
# Updated when INFRA-014 was written, session-085 (PROJECT_STATUS.md).
# Updated when the closed technical debt moved, session-085
# (PROJECT_STATUS.md; CLOSED_TECH_DEBT.md and BLOG_GENERATION_PROCESS.md
# new, location PLAN).
# Updated after INFRA-014, session-085 (PROJECT_STATUS.md, PROJECT_CORE.md).
# Updated for TD#202 and PERF-003, session-085 (PROJECT_STATUS.md).
# Updated when INFRA-015 was written, session-085 (PROJECT_STATUS.md).
# Updated after INFRA-015, session-085 (PROJECT_STATUS.md,
# CLOSED_TECH_DEBT.md).
# Updated for the PERF-002 rulings, session-086 (PROJECT_STATUS.md,
# perf_decisions.md).
# Updated after PERF-002, session-086 (PROJECT_STATUS.md,
# CLOSED_TECH_DEBT.md, perf_decisions.md).
# Updated after BP-150, session-086 (PROJECT_STATUS.md,
# CLOSED_TECH_DEBT.md, ftq_decisions.md, ibuf_decisions.md,
# ftq_ifu_interfaces.md, ifu_ibuf_interfaces.md).
# Updated when PERF-003 was written, session-086 (PROJECT_STATUS.md).
# Updated after PERF-003, BP-151 written, session-086
# (PROJECT_STATUS.md, perf_decisions.md).
# Updated after BP-151, BP-152 written, session-086
# (PROJECT_STATUS.md, ras_decisions.md, ras_interfaces.md,
# ftq_decisions.md).
# Updated after BP-152, BP-153 written, session-086
# (PROJECT_STATUS.md, CLOSED_TECH_DEBT.md, ras_decisions.md,
# ras_interfaces.md, ftq_decisions.md, ftq_entry_formats.md,
# ftq_ifu_interfaces.md, ftq_backend_interfaces.md).
# Updated for CLAUDE.md as Jeff edited it after BP-153, session-086
# (output filters and scratch scripts, one build at a time, the AREA,
# the header Status line).
# Updated after BP-153, BP-154 written, session-086
# (PROJECT_STATUS.md, CLOSED_TECH_DEBT.md, ras_decisions.md,
# ras_interfaces.md, ftq_backend_interfaces.md, ftq_entry_formats.md,
# ftb_decisions.md, ittage_interfaces.md, perf_decisions.md).
# Updated after BP-154 and PERF-004, session-086
# (PROJECT_STATUS.md, CLOSED_TECH_DEBT.md, ras_decisions.md,
# ras_interfaces.md, ftq_entry_formats.md, ftq_bpu_interfaces.md,
# ftq_ifu_interfaces.md, perf_decisions.md).
# Updated for PERF-004's acceptance, PERF-005 written, session-086
# (PROJECT_STATUS.md, CLOSED_TECH_DEBT.md, perf_decisions.md,
# ftq_ifu_interfaces.md).
# misc/ras_theory_of_operation.md removed from the list: Jeff replaced
# it with blogs/BLOG_bpu_23_ras_theory_of_op.md (7de430c); PROJECT_CORE.md
# updated to say so. 73 files.
# Updated at the end of session-086 (PROJECT_STATUS.md: the AREA
# withdrawn).
# Updated after PERF-005, session-087 (PROJECT_STATUS.md,
# CLOSED_TECH_DEBT.md, perf_decisions.md, ftq_decisions.md,
# fe_decisions.md, bp_arb_spec.md, sc_decisions.md,
# tage_cntrl_alloc_rules.md, sc_table_hash_rules.md,
# sc_table_interfaces.md, bp_history_decisions.md,
# bp_history_interfaces.md).
# Updated for the PA-direct FTB conf rewording, session-087
# (PROJECT_STATUS.md, ftb_confidence_override_rules.md).
# Updated after PERF-006, session-087 (PROJECT_STATUS.md,
# perf_decisions.md, ftq_decisions.md, fe_decisions.md,
# ftb_confidence_override_rules.md).
# Updated session-087, PF-10 labels corrected (PROJECT_STATUS.md,
# CLOSED_TECH_DEBT.md, perf_decisions.md).
# Updated after PERF-007, session-087 (PROJECT_STATUS.md,
# CLOSED_TECH_DEBT.md, perf_decisions.md).
# Updated when BP-155 was written, session-087 (PROJECT_STATUS.md,
# CLOSED_TECH_DEBT.md, perf_decisions.md).
# Updated after BP-155, session-087 (PROJECT_STATUS.md,
# CLOSED_TECH_DEBT.md, perf_decisions.md, loop_pred_interfaces.md,
# bp_cluster.md).
# Updated session-087, TD#223 closed and the CLAUDE.md search rule
# (CLAUDE.md, PROJECT_STATUS.md, CLOSED_TECH_DEBT.md).
# CLAUDE.md is checked from the repo root (UNKN) since session-074.
# Usage: ./check_planning.sh [-v|--verbose] [root]
#   root     the repo root, the directory that contains planning/;
#            default the current directory.
#   -v       list every file, MATCH lines included. Without it only the
#            DIFFER, MISSING and BADLOC lines are listed. The summary
#            line is printed either way.
# Exit status: 0 if every file matches, 1 otherwise.

VERBOSE=0
ROOT=""
for arg in "$@"; do
  case "$arg" in
    -v|--verbose) VERBOSE=1 ;;
    -h|--help)    sed -n '/^# Usage:/,/^# Exit status:/s/^# \{0,1\}//p' "$0"
                  exit 0 ;;
    -*)           printf 'check_planning.sh: unknown option %s\n' "$arg" >&2
                  exit 2 ;;
    *)            if [[ -n "$ROOT" ]]; then
                    printf 'check_planning.sh: more than one root\n' >&2
                    exit 2
                  fi
                  ROOT="$arg" ;;
  esac
done
ROOT="${ROOT:-.}"

PLAN="planning"
ARCH="planning/arch"
INTF="planning/interfaces"
TEST="planning/testbenches"
VERF="planning/verification"
SHOW="planning/showcase"
OBSV="planning/observ"
PDOC="planning/docs"
PERF="planning/perf"
MISC="misc"
UNKN="."

# One file per line: <location> <file> <md5 prefix, 12 chars>
# <location> is one of PLAN ARCH INTF TEST VERF SHOW OBSV PDOC PERF MISC UNKN. Blank lines and # are ignored.
read -r -d '' FILES <<'EOF'
PLAN  PROJECT_CORE.md                   7f8b5a2413fc
PLAN  PROJECT_STATUS.md                 21feffe60cf2
PLAN  CLOSED_TECH_DEBT.md               6e7570ac331c
PLAN  BLOG_GENERATION_PROCESS.md        830739c19059

UNKN  CLAUDE.md                         25dc83334671

ARCH  bp_arb_spec.md                    eed064d7ddef
ARCH  bp_cluster.md                     ed17dd185eec
ARCH  bp_history_decisions.md           d35d31b94594
ARCH  cachegen_decisions.md             de8bfe4e9845
ARCH  csr_decisions.md                  484fe6279bb8
ARCH  dcd_decisions.md                  8232e5fdf27f
ARCH  fe_decisions.md                   c9d52cfc312c
ARCH  ftb_decisions.md            d2ca8ed5f2be
ARCH  ftq_decisions.md            bba316f75a93
ARCH  ftq_entry_formats.md        147e74fc7e26
ARCH  ibuf_decisions.md                 36a96982352e
ARCH  icache_decisions.md               0e18fe32a823
ARCH  ifu_decisions.md            cbd1867428ab
ARCH  itlb_decisions.md                 d97092555525
ARCH  ittage_cntrl_ctr_update_rules.md  1c49fda9242e
ARCH  ittage_cntrl_decisions.md         28a3b83f2f34
ARCH  mmu_decisions.md                  be6a0ceaa8f5
ARCH  ras_decisions.md                  9cd318e6980e
ARCH  sc_decisions.md                   3fc3b07814c1
ARCH  sc_table_hash_rules.md            9e3048dae100
ARCH  sram_init.md                      d6cefefe7fc5
ARCH  tage_cntrl_uaon_update_rules.md   cbc6672c5f25
ARCH  tage_cntrl_alloc_rules.md         b732df4a378e
ARCH  tage_cntrl_decisions.md           e75047b88350
ARCH  tage_table_entry_formats.md       bfd6ee8f1d3d
ARCH  tage_table_hash_rules.md          d829daf22e1c
ARCH  ittage_table_hash_rules.md        e9d7d77217dc

ARCH  ittage_cntrl_alloc_rules.md       a61a19c81fa5
ARCH  ittage_cntrl_use_update_rules.md  b729da8f6a79
ARCH  ittage_cntrl_uaon_update_rules.md 562d1d5bd7a2
ARCH  ittage_table_entry_formats.md  a073973b4f8b
ARCH  tage_cntrl_ctr_update_rules.md    784755f5cc93
ARCH  tage_cntrl_use_update_rules.md    7f4e0d0e82a2
ARCH  ftb_confidence_override_rules.md  c8f67c73bec9
ARCH  pacino_cache.md                   f90a7b3ce267
ARCH  status_decisions.md               3451a10eeeaa
ARCH  pacino_features.md                547bdf4c7d67
TEST  fe_demo_tb_decisions.md           75eca1015b6e
TEST  tage_tb_decisions.md              ae2979a6d9f0
TEST  tage_mtb_decisions.md             33a02ac0df2c
TEST  sc_tb_decisions.md                85577a58ad65
TEST  manual_tb_decisions.md            9ac8ad00f83e
VERF  tage_coverage_plan.md             497bc9a790a3

INTF  ittage_table_interfaces.md        e185fef23e38
INTF  tage_table_interfaces.md          44e1ccc8e73b
INTF  bp_history_interfaces.md          ac78825fd5be
INTF  bpu_port_inventory.md             d6d9e24420b3
INTF  ftb_interfaces.md           c13ff7e4368c
INTF  ftq_backend_interfaces.md   1093eafd5bb3
INTF  ftq_bpu_interfaces.md       46e2b5194120
INTF  ftq_ifu_interfaces.md       aa96db087a90
INTF  ifu_ibuf_interfaces.md      b2843b8060e2
INTF  itlb_ifu_interfaces.md      32dc29fae399
INTF  itlb_l2tlb_interfaces.md    11a4dbe0981d
INTF  ptw_mem_interfaces.md       a7bb1b8e3253
INTF  ittage_interfaces.md        e1282d99a831
INTF  l1i_ifu_interfaces.md       5267cfdffe1c
INTF  loop_pred_interfaces.md     6234b927e96e
INTF  ras_interfaces.md           a74884b33209
INTF  sc_interfaces.md            7936cbf21f43
INTF  sc_table_interfaces.md      046c807dd24c
INTF  tage_interfaces.md          80e89e517207
INTF  ubtb_interfaces.md          a8e591bbeda2

OBSV  fe_trace_decisions.md           5ec595a73e62
OBSV  new_user_decisions.md           77e5b27cdb2e
SHOW  fe_demo_scenarios.md            575baed326ea
SHOW  showcase_release_decisions.md   5aed9f2b3171

PERF  perf_decisions.md               a92f22eff280

EOF

match=0; differ=0; missing=0; bad=0; total=0

while read -r loc file want; do
  [[ -z "$loc" || "$loc" == \#* ]] && continue
  total=$((total + 1))

  case "$loc" in
    PLAN|ARCH|INTF|TEST|VERF|SHOW|OBSV|PDOC|PERF|MISC|UNKN) rel="${!loc}/$file" ;;
    *) printf 'BADLOC   %s  (location "%s")\n' "$file" "$loc"
       bad=$((bad + 1)); continue ;;
  esac
  rel="${rel#./}"
  path="$ROOT/$rel"

  if [[ ! -f "$path" ]]; then
    printf 'MISSING  %s\n' "$rel"
    missing=$((missing + 1))
    continue
  fi
  got=$(md5sum "$path" | cut -c1-12)
  if [[ "$got" == "$want" ]]; then
    [[ $VERBOSE -eq 1 ]] && printf 'MATCH    %s\n' "$rel"
    match=$((match + 1))
  else
    printf 'DIFFER   %s  (got %s, want %s)\n' "$rel" "$got" "$want"
    differ=$((differ + 1))
  fi
done <<< "$FILES"

# A blank line before the summary only when lines were listed above it.
[[ $VERBOSE -eq 1 || $((differ + missing + bad)) -gt 0 ]] && echo
printf '%d match, %d differ, %d missing, %d bad location, of %d\n' \
  "$match" "$differ" "$missing" "$bad" "$total"

[[ $differ -eq 0 && $missing -eq 0 && $bad -eq 0 ]]
