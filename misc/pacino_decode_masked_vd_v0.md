<!-- SPDX-License-Identifier: CC-BY-4.0                        -->
<!-- Copyright (c) 2026 Jeff Nye, uarchlabs.com                -->
# pacino decode: masked vector instructions with vd = v0 are reserved

Input for an RTL task. Written 2026-11-27 by the perf-model session
(uarchlabs/ua-perf, task A9) after a cross-check of pacino's decoder
against the aspenapi operand-pattern catalogue and Spike. It describes
the problem and a high-level fix. The RTL session owns the design,
the decision record and the task breakdown.

Checked at pacino `0913cd0`, aspenapi `e6d1ecc`, ua-spike `ca279a6`
(upstream Spike `6e18887`).

---

## Summary

pacino decodes **271 vector instructions as legal when they are
masked (vm = 0) and their destination is v0**. The V 1.0 spec reserves
these encodings, and Spike raises illegal instruction on every one. No
DCD-32 class covers them. The fix is one decode-time check, on fixed
instruction fields only: vm = 0 and vd = 0, for every vector form
except those allowed to write v0. A form the check matches becomes
VOTHER (OP-V) or the VMEM default (loads), so the existing illegal
path applies.

---

## The problem

### What the spec says

RISC-V V 1.0, vector masking (`vector-common.adoc`, normative rule
`vreg_vmask_rsv`): the destination vector register group of a masked
instruction cannot overlap the source mask register v0. The exceptions
are a destination written with a mask value (compares, `vmadc`,
`vmsbc`) or with a reduction's scalar result. Encodings that break the
rule are reserved.

For `vadc` and `vsbc`, the spec also makes the encoding reserved when
the destination is v0. `vmerge` and `vfmerge` are masked forms (vm = 0
is fixed in their encodings), so the general rule applies to them.

Vector register groups are aligned to LMUL, so a destination group
overlaps v0 exactly when vd = 0. The check therefore needs no vtype:
it depends only on fixed instruction fields, so it belongs in decode.

### What Spike does

Spike raises illegal instruction on all 271. Most instructions run
`require_vm` (`riscv/decode_macros.h`):

    #define require_vm do { if (insn.v_vm() == 0) require(insn.rd() != 0); } while (0);

The arithmetic macros call it through `VI_CHECK_SSS` and related
checks. `vadc`/`vsbc` (`VI_VV_LOOP_WITH_CARRY`) and `vmerge`/`vfmerge`
(`VI_VV_MERGE_LOOP`, `VI_VF_MERGE_LOOP`) reach it through
`VI_CHECK_SSS`. `vmadc`/`vmsbc` use `VI_CHECK_MSS`, which does not
call `require_vm`, so they stay legal. Compares and reductions don't
call it either.

### What pacino does

Every one of the 271 decodes as legal: `is_illegal` is 0 and the
v_op_class is the normal one. `vec_rsv_field()` in
`rtl/core/frontend/decode/rtl/instr_decoder.sv` checks other fixed
fields, such as `vadc`/`vsbc` with vm = 1, but has no vd = v0 term.
The vector memory path has none either.

**Why the existing checks missed it:** the BP-124/BP-125 sweep oracle
(`tb/dec_sweep_expect.py`) takes legality from `spike-dasm`. A
disassembler decodes the fields; it does not run Spike's execution-time
`require_vm` check. So this class never showed up in VRSV.

### Why it matters

- **Spike disagrees.** On these words Spike traps and pacino executes,
  so commit-log comparisons against Spike diverge, as do any lockstep
  or co-simulation checks.
- **The model disagrees.** The model's decoder is generated from the
  same catalogue (aspenapi A5, with A6 checking that model and pacino
  decode tables agree). That catalogue marks these encodings reserved,
  as Spike does.
- **The architecture allows either, but RVA23 recommends a trap.**
  Behaviour on a reserved encoding is UNSPECIFIED. DCD-32's own ruling
  ("every other reserved vector encoding is illegal too") already
  chooses illegal for reserved vector encodings, so this is a gap in
  DCD-32's list, not a new policy.

---

## Which instructions

### Must become illegal when vm = 0 and vd = 0 (271)

Probe results by encoding group:

| Group | Count | pacino v_op_class families |
| --- | --- | --- |
| OPIVV / OPIVX / OPIVI | 29 / 31 / 21 | integer arithmetic, logical, shifts, min/max, saturating, narrowing (VNSRL, VNSRA, VNCLIP*), VRGATHER*, VSLIDEUP/DOWN, Zvbb (VANDN, VROL, VROR, VWSLL) |
| OPMVV / OPMVX | 47 / 33 | multiply, divide, widening, MAC, averaging, VZEXT/VSEXT, VSLIDE1*, VIOTA, VID, **VMSBF, VMSIF, VMSOF**, Zvbb unary (VBREV, VBREV8, VREV8, VCLZ, VCTZ, VCPOP_V) |
| OPFVV / OPFVF | 51 / 30 | FP arithmetic, FMA, widening, conversions (VFCVT, VFWCVT, VFNCVT, incl. _FF), VFSQRT, VFREC7, VFRSQRT7, VFCLASS, VFSLIDE1* |
| Vector loads | 20 | unit-stride (VLE), fault-only-first (VLFF), strided (VLSE), indexed (VLUXE, VLOXE), and the segment forms of each (VLSEG, VLSSEG, VLUXSEG, VLOXSEG) |
| Fixed vm = 0 forms | 9 | VADC (vvm, vxm, vim), VSBC (vvm, vxm), VMERGE (vvm, vxm, vim), VFMERGE (vfm) |

VMSBF, VMSIF and VMSOF write a mask but are **not** exempt: the spec
forbids a masked destination that overlaps v0 for these. VIOTA isn't
exempt either.

### Stay legal (do not add the check)

- **Integer compares, which write a mask:** VMSEQ, VMSNE, VMSLTU,
  VMSLT, VMSLEU, VMSLE, VMSGTU, VMSGT.
- **FP compares, which write a mask:** VMFEQ, VMFNE, VMFLT, VMFLE,
  VMFGT, VMFGE.
- **VMADC and VMSBC**, which write a carry/borrow mask, in every form.
- **Reductions**, which write a scalar result into element 0: VREDSUM,
  VREDAND, VREDOR, VREDXOR, VREDMINU, VREDMIN, VREDMAXU, VREDMAX,
  VWREDSUMU, VWREDSUM, and the FP forms VFREDUSUM, VFREDOSUM,
  VFREDMIN, VFREDMAX, VFWREDUSUM, VFWREDOSUM.
- **Stores**, every form. Bits 11:7 are vs3, the data source, not a
  destination.
- **VCPOP.M and VFIRST.M:** they write a scalar register, so bits
  11:7 are rd, not a vector destination, and the rule doesn't apply.
- **Forms already illegal with vm = 0 under DCD-32:** VMV.X.S,
  VFMV.F.S, VMV.S.X, VMVNR, VCOMPRESS, the mask logicals,
  whole-register loads and stores, and VLM/VSM. They need nothing new.
- **VSETVL/VSETVLI/VSETIVLI:** no vm field.

---

## Proposed solution (high level)

1. **Record the decision.** Amend DCD-32 with a new class, "masked
   destination overlaps v0", or add a new DCD (the next free number is
   DCD-38). Cite V 1.0 `vreg_vmask_rsv` and Spike's `require_vm`, and
   list the exempt families above.
2. **OP-V path:** in `vec_rsv_field(inst, c)`, return 1 when
   `inst[25] == 0` (vm = 0) and `inst[11:7] == 0` (vd = v0) and `c` is
   not in the exempt set. Use the exempt set, not a list of affected
   classes, so that a newly added v_op_class traps by default and has
   to be exempted on purpose. `decode_vec_one` already maps a 1 to
   VOTHER, and VOTHER is illegal (DCD-32, DCD-36).
   - For VADC, VSBC, VMERGE and VFMERGE, vm = 0 is the form itself, so
     the same test gives "vd = 0 is reserved". It sits beside
     VADC/VSBC's existing "vm = 1 is reserved" term.
3. **Vector memory path:** for a **load** (not a store) with vm = 0 and
   vd = 0, return the VMEM default, which is illegal. This covers every
   unit-stride, fault-only-first, strided and indexed load, and their
   segment forms. Whole-register loads and VLM are already illegal with
   vm = 0 and need nothing new.
4. **Interfaces:** no packet or port changes. An illegal packet stays
   as DCD-36 describes.

This is a small, purely combinational change: one 5-bit zero compare
on bits 11:7, AND'ed with !inst[25], then gated by the class.

---

## Verification

1. **Directed words** in `tb/tb_instr_decoder.sv`, expected illegal
   after the change:

   | Word | Instruction |
   | --- | --- |
   | `00a58057` | vadd.vv v0, v10, v11, v0.t |
   | `00a5c057` | vadd.vx v0, v10, a1, v0.t |
   | `00050007` | vle8.v v0, (a0), v0.t |
   | `0ca58007` | vloxei8.v v0, (a1), v10, v0.t |
   | `50a0a057` | vmsbf.m v0, v10, v0.t |
   | `40a58057` | vadc.vvm v0, v10, v11, v0 |
   | `5ca58057` | vmerge.vvm v0, v10, v11, v0 |
   | `5ca5d057` | vfmerge.vfm v0, v10, fa1, v0 |

   Expected legal, both before and after:

   | Word | Instruction |
   | --- | --- |
   | `02a58057` | vadd.vv v0, v10, v11 (unmasked) |
   | `60a58057` | vmseq.vv v0, v10, v11, v0.t |
   | `00a5a057` | vredsum.vs v0, v10, v11, v0.t |
   | `44a58057` | vmadc.vvm v0, v10, v11, v0 |
   | `00050027` | vse8.v v0, (a0), v0.t |

   All 13 are legal in pacino at `0913cd0`.

2. **Sweep oracle:** `spike-dasm` can't see this rule, so
   `tb/dec_sweep_expect.py` needs it as an explicit expectation: a new
   VRSV class, or a new rule, with its count reported like the other
   DCD-32 classes. Without this, the sweep will report the new illegal
   words as regressions.
3. **Cross-check from the perf-model side:** after the change, the
   aspenapi catalogue probe (all catalogue words through
   `ifu_rvc_exp` + `instr_decoder`) should show zero disagreements for
   this pattern. Ask the perf-model session to rerun it.

---

## Not in this task

- **Register-group overlap and alignment rules that depend on vtype**
  (misaligned vd/vs for LMUL > 1, widening and narrowing overlap
  constraints). These are reserved too but depend on vtype, not fixed
  fields, so they can't be checked statically in decode. Where pacino
  checks them is a separate decision.
- **Writes to a read-only CSR** (address bits 11:10 = 11, 0xC00–0xFFF).
  pacino decode accepts these, as it should: Spike raises the trap at
  CSR access, not at decode. When the CSR execute unit is built, it
  must raise illegal instruction for `csrrw`/`csrrwi` to such an
  address, and for `csrrs`/`csrrc` with rs1 ≠ x0 and `csrrsi`/`csrrci`
  with uimm ≠ 0. The aspenapi catalogue will record this as an access
  rule, not a decode-reserved encoding.
- **FENCE with fm = 1000 and sets other than rw,rw:** no change.
  pacino's DCD-29 (decode as FENCE) is correct, and the catalogue will
  be updated to match.
