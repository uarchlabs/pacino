# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Jeff Nye, uarchlabs.com
# SPDX-FileCopyrightText: 2026 Jeff Nye <jeff@uarchlabs.com>

# Makefile -- the performance harness and its trace tools (PERF-002,
# planning/perf/perf_decisions.md PF-2 to PF-20). Run from the
# repository root as make -C perf <target>.
#
# TARGETS:
#   all          the trace tools, pt_gen and the harness at head
#   tools        build/trace_count, build/veneer
#   pt_gen       build/pt_gen/Vpt_gen, the PF-17 generator
#                (rtl/mmu/ptw/tb/pt_gen.sv), built here so that no
#                build output lands under rtl/
#   harness      the Verilated wrapper and the C++ gasket,
#                build/<NAME>_s<SLOTS>/perf_fe, from the RTL under
#                SRC_ROOT
#   digest       print the build stamp of the trees as they stand (the
#                sha, the dirty mark, the input digest), building nothing
#   clean        remove build/
#
# THE REVISION (PF-5, PF-10). SRC_ROOT is the source root whose RTL is
# built: the repository itself by default (head), or the checkout of a
# release tag, or any copy of the tree. NAME names the build directory
# (default head).
#
# THE BUILD STAMP (PERF-004, TD#210; src/stamp.py). Every make of the
# harness writes build/<NAME>_s<SLOTS>/perf_stamp.h, the header the
# harness includes, and perf_inputs.txt beside it, each only when its
# text changes; the binary depends on the header. It holds:
#   - the sha of SRC_ROOT (git -C SRC_ROOT rev-parse HEAD), or
#     "unversioned";
#   - the dirty mark: "clean", or "dirty:" and the areas with tracked
#     changes or untracked files, rtl (SRC_ROOT's rtl/) and perf (this
#     tree's perf/), from git status --porcelain;
#   - THE INPUT DIGEST, the SHA-256 over every build input in a fixed
#     order (H_INPUTS: the harness sources, the wrapper, every RTL file
#     and package Verilated, this Makefile and the makefiles it reads),
#     the make variables that reach the build (STAMP_VARS) and the tool
#     versions. perf_inputs.txt is the manifest it is taken over.
# These are the build's only git calls, both read-only. Each run writes
# the three to its CSV row (PF-9). make digest prints them for the trees
# as they stand, so that a tree's digest can be compared with a
# baseline's rows without a build.
#
# NUM_PRED_SLOTS (BP-128): SLOTS=2 (default) or 1, the
# bp_defines_pkg build knob BP_NUM_PRED_SLOTS.
#
# A performance run gates no push (PF-9): nothing here is in
# tools/regress.sh, which reads only Makefiles under rtl/.

RVA_ROOT ?= $(abspath ..)
include $(RVA_ROOT)/rtl/Vars.mk

SRC_ROOT ?= $(RVA_ROOT)
NAME     ?= head
SLOTS    ?= 2
# BP-153: RAS_COMMIT_ENTRIES of the SRC_ROOT tree, for the RAS
# classification's commit-stack model (ras_class.h). 64 at head since
# BP-153.
RAS_COMMIT ?= 64
# BP-153: and its RAS_SPEC_ENTRIES (16 at head: BP-153's 32, RC11, was
# reverted by BP-154).
RAS_SPEC   ?= 16
# The build's -j: 75% of the hardware threads, at least 1 (PF-22).
JOBS     ?= $(shell n=$$(( $$(nproc) * 3 / 4 )); [ $$n -ge 1 ] || n=1; \
              echo $$n)

ifeq ($(VERBOSE),1)
  Q        :=
  VSILENCE :=
else
  Q        := @
  VSILENCE := > /dev/null
  MAKEFLAGS += -s --no-print-directory
endif

BUILD   := build
CXX     ?= g++
CXXOPT  := -O2 -std=c++17 -Wall -Wextra
PERFSRC := src

.DEFAULT_GOAL := all
.PHONY: all tools pt_gen harness twin twin_block_test twin_loop_test \
        twin_slot_test digest clean FORCE

all: tools pt_gen harness

# -- the trace tools ----------------------------------------------------
TOOL_COMMON := $(PERFSRC)/cbp_trace.cc
TOOL_HDRS   := $(PERFSRC)/cbp_trace.h $(PERFSRC)/perf_util.h

tools: $(BUILD)/trace_count $(BUILD)/veneer

$(BUILD)/trace_count: $(PERFSRC)/trace_count.cc $(TOOL_COMMON) $(TOOL_HDRS)
	@mkdir -p $(BUILD)
	@echo "[compiling]  $@"
	$(Q)$(CXX) $(CXXOPT) -o $@ $(PERFSRC)/trace_count.cc $(TOOL_COMMON) \
	  -lz -pthread

$(BUILD)/veneer: $(PERFSRC)/veneer.cc $(TOOL_COMMON) $(TOOL_HDRS)
	@mkdir -p $(BUILD)
	@echo "[compiling]  $@"
	$(Q)$(CXX) $(CXXOPT) -o $@ $(PERFSRC)/veneer.cc $(TOOL_COMMON) \
	  -lz -pthread

# -- pt_gen (PF-17), the rtl/mmu/ptw build_pt_gen recipe into build/ ----
PTW_TB   := $(RVA_ROOT)/rtl/mmu/ptw/tb
PKG_SRCS := \
  $(RVA_ROOT)/rtl/core/frontend/bpu/rtl/bp_defines_pkg.sv \
  $(RVA_ROOT)/rtl/core/frontend/bpu/rtl/bp_structs_pkg.sv \
  $(RVA_ROOT)/rtl/core/frontend/decode/rtl/decode_pkg.sv \
  $(RVA_ROOT)/rtl/core/csr/rtl/csr_pkg.sv
GEN_FLAGS := --sv -Wall -Wno-UNUSED -Wno-IMPORTSTAR --timing \
             -Wno-DECLFILENAME -Wno-SYNCASYNCNET

pt_gen: $(BUILD)/pt_gen/Vpt_gen

$(BUILD)/pt_gen/Vpt_gen: $(PTW_TB)/pt_gen.sv $(PTW_TB)/pt_build_pkg.sv
	@echo "[compiling]  pt_gen"
	$(Q)$(VERILATOR) --binary $(GEN_FLAGS) --top-module pt_gen \
	  --Mdir $(BUILD)/pt_gen $(PKG_SRCS) $(PTW_TB)/pt_build_pkg.sv \
	  $(PTW_TB)/pt_gen.sv $(VSILENCE)

# -- the harness (PF-3) -------------------------------------------------
# The RTL source list is SRC_ROOT's own fe_top_srcs.mk, read with
# RVA_ROOT set to SRC_ROOT, so that a revision builds from its own tree.
PERF_ROOT  := $(RVA_ROOT)
RVA_ROOT   := $(SRC_ROOT)
include $(SRC_ROOT)/rtl/core/frontend/fe_top/fe_top_srcs.mk
RVA_ROOT   := $(PERF_ROOT)

HDIR      := $(BUILD)/$(NAME)_s$(SLOTS)
HBIN      := $(HDIR)/perf_fe
HSRC      := $(PERFSRC)/harness
SLOT_DEFS := $(if $(filter 1,$(SLOTS)),$(FE_SLOT1_DEFS))
H_VFLAGS  := --sv -Wall -Wno-UNUSED -Wno-IMPORTSTAR --no-timing \
             $(FE_WAIVERS) $(FE_SIM_FLAGS) $(SLOT_DEFS) -O3 \
             --x-assign fast --x-initial fast
# The sha, the dirty mark and the digest come from the stamp header in
# HDIR (THE BUILD STAMP), not from a define.
H_COPT    := -O2 -std=c++17
H_CFLAGS  := $(H_COPT) -DPERF_SRC_ROOT=\\\"$(SRC_ROOT)\\\" \
             -DPERF_BUILD_NAME=\\\"$(NAME)\\\" -DPERF_SLOTS=$(SLOTS) \
             -DPERF_RAS_COMMIT=$(RAS_COMMIT) -DPERF_RAS_SPEC=$(RAS_SPEC)
H_CXX     := $(abspath $(HSRC)/perf_fe.cc) $(abspath $(HSRC)/supply.cc) \
             $(abspath $(PERFSRC)/cbp_trace.cc)
# The SystemVerilog the build Verilates, in command-line order.
H_SV      := sv/perf.vlt $(FE_TOP_SRCS) $(FE_PTW_SRCS) \
             $(CSR_DIR)/tb/csr_tb_pkg.sv sv/perf_top.sv
# PERF-004: csr_tb_pkg.sv is Verilated and was not a dependency, so a
# change to it rebuilt nothing; it is now (in H_SV).
H_DEPS    := $(sort $(wildcard $(HSRC)/*.cc $(HSRC)/*.h $(HSRC)/*.vlt)) \
             $(TOOL_COMMON) $(TOOL_HDRS) $(H_SV)

# ---- THE BUILD STAMP (PERF-004, TD#210; see the header) ---------------
STAMP_PY  := $(PERFSRC)/stamp.py
STAMP_H   := $(HDIR)/perf_stamp.h
STAMP_MAN := $(HDIR)/perf_inputs.txt
# Every input, in the order the digest takes them: H_DEPS, then the
# makefiles that set the build (this one, rtl/Vars.mk, SRC_ROOT's
# fe_top_srcs.mk) and the stamp script itself.
H_INPUTS  := $(H_DEPS) Makefile $(PERF_ROOT)/rtl/Vars.mk \
             $(SRC_ROOT)/rtl/core/frontend/fe_top/fe_top_srcs.mk $(STAMP_PY)
# The make variables that reach the build, and the tools.
STAMP_VARS := --var "SLOTS=$(SLOTS)" --var "RAS_SPEC=$(RAS_SPEC)" \
              --var "RAS_COMMIT=$(RAS_COMMIT)" --var "H_VFLAGS=$(H_VFLAGS)" \
              --var "H_COPT=$(H_COPT)" --var "LDFLAGS=-lz" \
              --tool "verilator=$(VERILATOR) --version" \
              --tool "cxx=$(CXX) --version"
STAMP_RUN := python3 $(STAMP_PY) --src-root $(SRC_ROOT) \
             --perf-root $(PERF_ROOT) $(STAMP_VARS)

harness: $(HBIN)

# Rewritten only when the stamp changes (stamp.py), so FORCE runs the
# script every time and the binary rebuilds only on a change.
$(STAMP_H): FORCE
	@mkdir -p $(HDIR)
	$(Q)$(STAMP_RUN) --header $@ --manifest $(STAMP_MAN) $(H_INPUTS)

FORCE:

$(HBIN): $(H_DEPS) $(STAMP_H)
	@echo "[compiling]  $(HBIN) from $(SRC_ROOT)"
	$(Q)$(VERILATOR) --cc --exe --build -j $(JOBS) $(H_VFLAGS) \
	  --top-module perf_top --Mdir $(HDIR) -o perf_fe \
	  -CFLAGS "$(H_CFLAGS) -I$(abspath $(PERFSRC)) -I$(abspath $(HDIR))" \
	  -LDFLAGS -lz $(H_SV) $(H_CXX) $(VSILENCE)
	$(Q)$(HBIN) --stamp

# ---- THE TWINS (PERF-005 Phase 4, PERF-007) ---------------------------
# pacino's predictors as CBP2025 predictors (perf/src/twin): one source,
# one entry per twin, each with its switches (pac_cfg.h). Built from a
# COPY of tools/cbp2025's framework (lib, scripts, Makefile, cbp.h) in
# build/twin_cbp, never in the submodule: bin/cbp.<twin> there. The
# framework's Makefile tracks no header, so each twin's objects and binary
# are removed first and every twin is rebuilt from the source as it
# stands.
#   pac_sw_p005  the PERF-005 mode: TAGE alone, the branch PC, PERF-005's
#                history (PERF-007 Phase 1, against perf005_twin.csv)
TWIN_DIR  := $(BUILD)/twin_cbp
TWIN_CBP  := $(RVA_ROOT)/tools/cbp2025
TWIN_INC  := -I$(abspath $(PERFSRC)/twin) -I$(abspath $(HSRC))
TWIN_SRCS := $(PERFSRC)/twin/cond_branch_predictor_interface.cc \
             $(PERFSRC)/twin/sources.mk
TWIN_OFF  := -DPAC_TWIN_SC=0 -DPAC_TWIN_LOOP=0 -DPAC_TWIN_FAST=0
#   pac_sw_tage  pac_SW_TAGE: TAGE alone in pacino's blocks, block-start
#                PC, per-block history (PERF-007 Phase 2)
#   pac_dg_hist  diagnostic: pac_SW_TAGE with the branch PC and PERF-005's
#                aging, so only the history differs from pac_sw_p005
#   pac_dg_brpc  diagnostic: pac_SW_TAGE with the branch PC (its own aging)
#   pac_sw_1p        pac_SW_1P: TAGE, SC, the loop predictor and the fast
#                    path, one slot (PERF-007 Phase 3)
#   pac_sw_1p_fpoff  pac_SW_1P with the fast path off
#   pac_sw_1p_sc     TAGE and SC alone
#   pac_sw_1p_lp     TAGE and the loop predictor alone
#   The loop rule is PAC_TWIN_LP_MINITR 1 in every twin (pac_cfg.h; TD#224,
#   the RTL's LP_MIN_ITR since BP-155). PERF-007's pac_sw_1p_m1 twins were
#   that rule as a proposal and are now pac_sw_1p, _fpoff and _lp.
#   pac_sw_1p_m3, pac_sw_1p_fpoff_m3  pac_SW_1P and its fast-path-off
#                    variant at PAC_TWIN_LP_MINITR 3, a result for the
#                    record (BP-155 Phase 2), not PF-5
#   pac_sw_2p        pac_SW_2P: pac_SW_1P at NUM_PRED_SLOTS 2, one copy of
#                    TAGE, SC's tables and the loop predictor per slot
#                    (BP-155 Phase 2; pac_twin.h)
#   pac_sw_2p_fpoff  pac_SW_2P with the fast path off
#   pac_sw_2p_k1     THE CHECK: the pac_SW_2P source at one slot, which
#                    must equal pac_sw_1p row for row
TWINS     := pac_sw_p005 pac_sw_tage pac_dg_hist pac_dg_brpc pac_sw_1p \
             pac_sw_1p_fpoff pac_sw_1p_sc pac_sw_1p_lp pac_sw_1p_m3 \
             pac_sw_1p_fpoff_m3 pac_sw_2p pac_sw_2p_fpoff pac_sw_2p_k1
DEFS_pac_sw_p005 := -DPAC_TWIN_P005=1 $(TWIN_OFF) -DPAC_TWIN_SLOTS=1
DEFS_pac_sw_tage := -DPAC_TWIN_P005=0 $(TWIN_OFF) -DPAC_TWIN_SLOTS=1
DEFS_pac_dg_hist := $(DEFS_pac_sw_tage) -DPAC_TWIN_DIAG_BRPC=1 \
                    -DPAC_TWIN_DIAG_AGECOND=1
DEFS_pac_dg_brpc := $(DEFS_pac_sw_tage) -DPAC_TWIN_DIAG_BRPC=1
TWIN_1P   := -DPAC_TWIN_P005=0 -DPAC_TWIN_SLOTS=1
DEFS_pac_sw_1p       := $(TWIN_1P) -DPAC_TWIN_SC=1 -DPAC_TWIN_LOOP=1 \
                        -DPAC_TWIN_FAST=1
DEFS_pac_sw_1p_fpoff := $(TWIN_1P) -DPAC_TWIN_SC=1 -DPAC_TWIN_LOOP=1 \
                        -DPAC_TWIN_FAST=0
DEFS_pac_sw_1p_sc    := $(TWIN_1P) -DPAC_TWIN_SC=1 -DPAC_TWIN_LOOP=0 \
                        -DPAC_TWIN_FAST=0
DEFS_pac_sw_1p_lp    := $(TWIN_1P) -DPAC_TWIN_SC=0 -DPAC_TWIN_LOOP=1 \
                        -DPAC_TWIN_FAST=0
DEFS_pac_sw_1p_m3       := $(DEFS_pac_sw_1p) -DPAC_TWIN_LP_MINITR=3
DEFS_pac_sw_1p_fpoff_m3 := $(DEFS_pac_sw_1p_fpoff) -DPAC_TWIN_LP_MINITR=3
TWIN_2P   := -DPAC_TWIN_P005=0 -DPAC_TWIN_SLOTS=2
DEFS_pac_sw_2p       := $(TWIN_2P) -DPAC_TWIN_SC=1 -DPAC_TWIN_LOOP=1 \
                        -DPAC_TWIN_FAST=1
DEFS_pac_sw_2p_fpoff := $(TWIN_2P) -DPAC_TWIN_SC=1 -DPAC_TWIN_LOOP=1 \
                        -DPAC_TWIN_FAST=0
DEFS_pac_sw_2p_k1    := $(DEFS_pac_sw_1p)
twin:
	@mkdir -p $(TWIN_DIR)
	$(Q)rsync -a --exclude '*.o' --exclude '*.a' $(TWIN_CBP)/lib \
	  $(TWIN_CBP)/scripts $(TWIN_CBP)/Makefile $(TWIN_CBP)/cbp.h $(TWIN_DIR)/
	$(Q)for t in $(TWINS); do \
	  mkdir -p $(TWIN_DIR)/entries/$$t && \
	  cp $(TWIN_SRCS) $(TWIN_DIR)/entries/$$t/ && \
	  rm -rf $(TWIN_DIR)/build/$$t $(TWIN_DIR)/bin/cbp.$$t || exit 1; \
	done
	$(Q)set -e; $(foreach t,$(TWINS),$(MAKE) -C $(TWIN_DIR) ENTRY=$(t) \
	  TWIN_INC="$(TWIN_INC)" TWIN_DEFS="$(DEFS_$(t))";)

# THE BLOCK TEST (PERF-007 Phase 2): the directed test of the twin's block
# formation (src/twin/block_test.cc, pac_block.h), at both slot counts.
# Built and run; exit 0 only when every check passes.
BLOCK_TEST := $(BUILD)/twin_block_test
twin_block_test:
	@mkdir -p $(BUILD)
	@echo "[compiling]  $(BLOCK_TEST)"
	$(Q)$(CXX) $(CXXOPT) -I$(PERFSRC)/twin -o $(BLOCK_TEST) \
	  $(PERFSRC)/twin/block_test.cc
	$(Q)$(BLOCK_TEST)

# THE LOOP TEST (PERF-007 Phase 3): the directed test of the proposed loop
# rule PAC_TWIN_LP_MINITR (src/twin/loop_test.cc, pac_loop.h), run at the
# proposed value 1. At 0 (the current rule) its case Z fails.
LOOP_TEST := $(BUILD)/twin_loop_test
twin_loop_test:
	@mkdir -p $(BUILD)
	@echo "[compiling]  $(LOOP_TEST)"
	$(Q)$(CXX) $(CXXOPT) -I$(PERFSRC)/twin -I$(HSRC) -o $(LOOP_TEST) \
	  $(PERFSRC)/twin/loop_test.cc
	$(Q)$(LOOP_TEST) 1

# THE SLOT TEST (BP-155 Phase 2): the directed test of the twin's copy
# selection (src/twin/slot_test.cc, pac_twin.h S1-S5), built and run at
# NUM_PRED_SLOTS 2 and 1. Exit 0 only when every check passes at both.
SLOT_TEST := $(BUILD)/twin_slot_test
twin_slot_test:
	@mkdir -p $(BUILD)
	$(Q)set -e; for k in 2 1; do \
	  echo "[compiling]  $(SLOT_TEST)_k$$k"; \
	  $(CXX) $(CXXOPT) -DPAC_TWIN_SLOTS=$$k -I$(PERFSRC)/twin -I$(HSRC) \
	    -o $(SLOT_TEST)_k$$k $(PERFSRC)/twin/slot_test.cc; \
	  $(SLOT_TEST)_k$$k; \
	done

# The stamp of the trees as they stand, with no build (TD#210): compare
# it with a baseline row's sha, dirty and input_digest.
digest:
	$(Q)$(STAMP_RUN) --print $(H_INPUTS)

clean:
	@echo "[cleaning]   perf"
	$(Q)rm -rf $(BUILD)
