# PERF-005 Phase 4, PERF-007: one source, every twin. Each twin is an entry
# of the CBP framework copy under perf/build/twin_cbp (perf/Makefile twin),
# built by its own make call with ENTRY (the twin's name), TWIN_INC
# (perf/src/twin and perf/src/harness, for tage_hash.h) and TWIN_DEFS (its
# switches, pac_cfg.h) on the make line.
ENTRY_SRCS := \
  entries/$(ENTRY)/cond_branch_predictor_interface.cc

ENTRY_INCS := $(TWIN_INC) $(TWIN_DEFS) -DPAC_TWIN_NAME=\"$(ENTRY)\"
