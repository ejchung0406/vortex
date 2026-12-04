# Upstream PR candidates

Findings from the Vortex fork `feature/dxa-borrowing`, checked through `48a009afb` on 2026-12-03. [Items 72–77](#merged-since-2026-11-26) record six fixes merged into the fork. Numbers are SimX unless labelled otherwise. The `h200s` study profile models 22 SMs and one 800 GB/s HBM3e stack.

## Earlier candidates and measurements

The table indexes the first 50 findings. Its status and next-step columns record the assessment at the time. Items 51–71 below continue the dated record through 2026-11-25. Earlier measurements use the revision and settings shown at the time. Items 10, 23 and 71 identify settings removed from the fork. “On fork” denotes a local implementation and “verified” denotes a measured acceptance test. Neither status establishes upstream acceptance.

| # | Topic | Kind | Status | Left before sending |
|---|---|---|---|---|
| 1 | DRAM model: HBM3E type, scheduler window, bank groups, 1 KB interleave | feature | on fork (299605e51), SimX + rtlsim | row timings are placeholders; review |
| 2 | Streaming test with a CUDA-shaped access pattern (`bwstream -b`) | test | on fork (601a1d482) | short README |
| 3 | Decode GEMM test `gemm_block` (load and DXA staging, two roles, rates, per-CTA walk quartiles) | test | on fork (3d21214d2..b56fc65e4), passes | CI case |
| 4 | DXA dispatch prefers an idle worker | fix, SimX/RTL parity | on fork, RTL b0adb2663; rtlsim 66,067 -> 60,307 | review |
| 5 | DXA engine on several memory ports | feature | SimX only; ports alone give nothing (see 24) | superseded by 24 |
| 6 | Core limits that hold the compute roof | config | profile values; rtlsim 118,350 -> 35,006 (SimX 118,418 -> 33,419) | defaults vs profile-only |
| 7 | Smaller findings | notes | see below | |
| 8 | **DXA workers per SM scale with the number of SMs simulated** (1 at 1-15 cores, 2 at 16-23, 16 at 132) | **bug** (config + stale doc) | found; profile works around it; `VX_CFG_DXA_MEM_PORTS` has no reader | report; pick the per-SM count |
| 9 | **SimX dcache returns a younger store's data to an older load** | **bug** (wrong results) | fixed on fork dab77b7f2 + 51a4cce00, test `war_order`, reviewed twice; rtlsim passes it (16x16 write-back: 1,296,287 vs SimX 1,295,606) | h200s-size rtlsim still running; CI case added locally (0c75a1dcd) |
| 10 | A forwarded D-cache fill was replayed when the response queue filled | SimX timing | Fixed. Since 2026-11-27 SimX holds the fill until the queue accepts it, as in RTL (item 76). | |
| 11 | **Runtime: device address can alias a CP host region** | **bug** (crash or silent corruption) | fixed on fork b974a9e98 (simx), 51a4cce00 (rtlsim) | foldsim, firesim |
| 12 | **DXA memory tag too narrow for more in-flight slots** | **bug** (RTL does not elaborate) | fixed on fork 348263623, rtlsim builds and passes | review |
| 13 | **rtlsim stopped at time 0 on H100-shaped profiles with WGMMA** | **bug** (RTL/profile mismatch) | fixed on fork 86143baa1; 32 threads / 16 banks and the h200s shape pass on rtlsim | review |
| 14 | wgmma throughput: one shared B buffer puts the four tensor blocks in lockstep | performance | SimX patch `wgmma_tbuf.patch` (340 -> 1,326..2,989); not on fork | set aside: 17 reaches the part's rate without more ports |
| 15 | FIFO L2 makes disjoint SMs slow each other | calibration | pseudo-LRU set in `h200s` (9c27e289a) | propose as a default? |
| 16 | L1 dcache and shared memory both at full size (484 KB vs the part's 256 KB pool) | profile accuracy | found, in every profile from Volta on | decide the split |
| 17 | Tensor-memory engine: B fetched two blocks ahead, A read by bank rows | performance (design change) | on fork, RTL + SimX (93a8adad4, 055e5d12d, merge 303d10c29), on in `h200s`: 1,787 -> 3,684 FLOPs/clock/SM (H200 4,096 at the measured clock, M2); rtlsim/SimX within 1% | the upstream TMEM branch must land first; logic depth and area not measured |
| 18 | A barrier waited for the whole core's LSU to drain | design property, performance | on fork, RTL + SimX (9215d3f88, caa4fcd4d, merge 7658376d9); scope-1 review fixes and parity cases (VM, link, back-pressured bank, sparse WGMMA) merged 18deea5da; on in `h200s`: load-staged decode 15.08 -> 21.06 GB/s per SM (21.03 after the fixes, x1.40), no two-state rate | logic depth; sliced dcache crossbar and shared-dcache arbiter documented, not covered |
| 19 | New kernels on the tensor-memory engine (`gemm_tmem`, `gemm_tmem_decode`) | tests | patch `gemm_tmem.patch`; 3,334 FLOPs/clock and 82 GB/s per SM | put on the fork after 22 and 24 |
| 20 | DXA and shared-memory port against the real part | calibration | merged into 24 and 27 | |
| 21 | What the real H200 measurements changed (per-SM ingest ~210 GB/s, GPC limit 1.28 TB/s, co-residency starves) | study direction | measured; `tpc-placement-and-borrowing.md` | not an upstream item |
| 22 | **A lone warp executes one instruction per ~11 cycles** (stalled until decode at every instruction) | design (since 2021), performance | measured: H200 one warp up to ~1 instr/cycle, Vortex 11.75 cycles/instr (RTL = SimX on 52 cases); pipelined sequential fetch `VX_CFG_FETCH_INFLIGHT` in RTL + SimX on `feature/warp-rate` (4c0cf2c81): one warp 11.81 -> 3.84, rtlsim = SimX on 49 of 52 rows, the rest within 0.05%; now on the work branch and set in `h200s` (see "Update to 22", 2026-11-22) | logic depth; next limits are items 39 and 40 |
| 23 | L2 also replayed a forwarded fill under backpressure | SimX timing | Fixed. Since 2026-11-27 SimX holds the fill until the queue accepts it, as in RTL (item 76). | |
| 24 | DXA against the real part's copy curves (16 points) | calibration (design changes) | SimX knobs in `dxa_lmem_calib.patch`: 13 of 16 points within 10%; not on fork | redo after 22; RTL |
| 25 | The megapage heap leaves the first 2 MB on 4 KB pages | runtime behaviour | found; test-side workaround | decide whether to change the mapping |
| 26 | **SimX routed a tile-buffer word by comparing descriptor bases** | **bug** (abort) | fixed on fork 0c1054236 | review |
| 27 | The shared-memory DMA port is exclusive between DXA writes and tile-buffer reads | calibration (design change) | `VX_CFG_LMEM_TCU_RDPORT` in RTL + SimX, merged (bd1ca451d, bb5d16d87), on in `h200s`: decode on one SM 81.5 -> 100.5 GB/s | a bench for the row-read wait rule; logic depth |
| 28 | **Debug builds fail on both drivers** (`__assert` in `sw/common/util.h` clashes with glibc) | **bug** (build) | found, not fixed; no SimX build without NDEBUG compiles | rename the macro |
| 29 | **Every FP operation serialises on fflags** (one FP op per ~21 cycles per warp) | design, performance | `VX_CFG_FFLAGS_ACCUM` in RTL + SimX on `feature/warp-rate` (ea56a3ae3), rtlsim = SimX on every `warp_rate` row; one warp `fma_ind8` (8 warps x 8 threads build) 2,686 -> 1,388 cycles per iteration; now on the work branch and set in `h200s` | decide the fflags rule; logic depth |
| 30 | 16-byte loads unavailable at XLEN 64 (`LDST_WIDE` needs FLEN 32) | ISA / config limit | found | decide whether to allow it at FLEN 64 |
| 31 | **SimX adds one register per direction on the DXA's socket memory path** | SimX/RTL divergence, timing | fix in `dxa_mc_parity.patch`, not applied: h200s `-n32` rtlsim 201,583, SimX 182,421 today (-9.5%), 219,161 with the patch (+8.7%) | a second, depth-dependent difference remains; 4-8 cores still +4.8% / -3.4% |
| 32 | DXA perf counters: SimX sums all sockets, rtlsim reports socket 0 | SimX/RTL divergence, counters | found | pick one meaning |
| 33 | **SimX local memory slept with a packet in flight to it** (hang with 2+ DXA workers) | **bug** (hang) | fixed on fork fad1f31d7; reproduces on upstream/master (`sgemm2_dxa`, 2-8 workers) | commit on a PR branch, CI case |
| 34 | LR/SC at large configurations is slow, not livelocked | behaviour, performance | measured (`amo -t lrsc_counter`, h200s) | none; note only |
| 35 | **upstream/master SimX does not build in a TCU configuration without WGMMA** (`decode_descs` guard) | **bug** (build, upstream) | found, not fixed | guard the call or move the definition |
| 36 | **SimX freed a warp's instruction-buffer slot one cycle later than `VX_ibuffer`** (instruction arriving at an empty buffer) | SimX/RTL divergence, timing | fixed (4c0cf2c81), now on the work branch; invisible with one fetch in flight, 8% with four | review |
| 37 | **The host runtime stub `libvortex.so` was not rebuilt when CONFIGS change** (a default-built stub under an h200s simulator) | **bug** (build; wrong cycle counts under VM) | fixed on fork (84c36cefc, merge d1e537603): `bar_vis` 165,633 vs 154,182, `bwstream` one SM 156,327 vs 107,249 | why a 256 MB shift costs 7-31% is not traced |
| 38 | **The kernel library's CTA entry has the same missing stamp** (OpenCL/HIP apps) | **bug** (build) | found, not fixed | add a flag stamp |
| 39 | An empty cycle between instructions in the lane dispatch; three front-end registers without a function | design, performance (calibration knobs) | four knobs in RTL + SimX, merged 447824a88, defaults keep old timing; `h200s` settings in local commits 4001ed275, 602af5c84; branch-dense overshoot accepted (1.77 vs 1.16 instr/cycle) | h200s-size rtlsim references; H200 code-size sweep (preliminary); logic depth |
| 40 | **SimX's LSU input holds 2 packets, the RTL 3; SimX couples lane-dispatch blocks** (units narrower than the warp) | SimX/RTL divergence, timing | fixes on `feature/lane-parity-r` (136393828, 5dd6109de), not merged | rebase onto 602af5c84; two rows still open |
| 41 | `bar_vis` is bistable at the dcache capacity boundary | test design, measurement caveat | found; h200s-size SimX 127k-165k cycles with no relation to removed latency; a case off the boundary on `feature/lane-parity-r` (46c1dbadf) | do not use its cycle count for parity |
| 42 | Two one-cycle differences on the dcache miss path (lookup stage; miss-to-fill 34 vs 35 cycles) | SimX/RTL divergence, timing | found, open | pin in the RTL |
| 43 | Shared-memory stores: one 8-lane block request per cycle (4.02 cycles per 32-thread store; 12 for 4-byte-spaced stores) | design inefficiency | diagnosed (`sm-rate.md`, interim), not fixed | design a fix |
| 44 | The DXA engine moves one 64 B line per cycle on its memory port; a 610-cycle issue loop per 16 KB tile | design, performance | diagnosed (`sm-rate.md`, interim): ~52 B/clock, part 103.5 | choose port and issue changes |
| 45 | `fedp.h` `reduce_f8` shifts by a negative count | undefined behaviour, results unaffected | fix on `perf/fix3` (9eecced2b), not merged; results unchanged over 45M evaluations | merge |
| 46 | **SimX: a DRAM read held in Ramulator across reset answers later and wraps the in-flight count** | **bug** (latent) | fix on `perf/fix3` (214cff19b), not merged; never reached in 320 runs, unit test only | merge |
| 47 | **`dogfood` sub-test `bar` fails at default arguments, on upstream/master too** (1,008 result errors) | **bug** (test) | found, not fixed; CI never runs it that way | find the cause |
| 48 | The kernel image upload is inside the measured window | measurement caveat | found; `bwstream` 22 cores 135,815 -> 138,679 from image size alone; fixed for these tests on `feature/noc` (3b4031f34) | none; note |
| 49 | Network model, steps 0-1 | feature (study) | on `feature/noc` (ffb5f9b74), RTL + SimX, review findings fixed; not merged | lane-shape parity (RTL round trip ~105 cycles vs SimX 87) |
| 50 | SimX host-speed stack (59 commits); its sweep tool counted empty logs as identical | performance (simulator), tooling defect | merged and pushed (a2341f5f7); cycle-identical in three build modes; 2.0-7.0x wall on h200s cases; sweep fixed and rerun: 310 identical | none |
| – | DXA copy on 4 cores: SimX 19,874 vs rtlsim 18,321 cycles (8.5%) | unexplained divergence | noted under 23 | find the cause |
| – | Plain-load calibration: L1 input limit (~139 GB/s per SM), candidate `VX_CFG_DCACHE_READ_MERGE_LINE` | calibration (not adopted) | SimX only, `ld_calib.patch` | keep as a candidate until item 22 lands |
| M1 | cuBLAS 13.4 returns NaN or wrong values for BF16 GEMMs under an MPS active-thread percentage | real-GPU measurement hazard, not a Vortex item | measured (`h200-go-nogo.md` §3) | none: MPS-percentage results invalid, TPC masks used |
| M2 | The tensor-core roof per actual SM clock is 4,096 FLOPs; "3,786 per clock" used the wrong clock | real-GPU measurement, not a Vortex item | measured (`h200-wgmma-width.md`) | items 14, 17 and 19 preserve the historical comparison. The `h200s` description was corrected on 2026-11-25 |

Issue texts in English for 9, 10, 11: `upstream-issue-drafts.md`. Upstream `master` checked at ccf811e11 (2026-11-20): the affected files are unchanged there.

---

## 1. DRAM model

**Problem.** With the stock model the memory delivers far less than its nominal
bandwidth once many SMs read at once (33 SMs streaming on a quarter H200:
16-22% of the peak), and a decode GEMM slows down per SM as SMs are added
(+33% at 11 SMs, +113% at 22).

**Causes found, each measured on `h200s`.**

| Cause | Stock | Changed to | Evidence |
|---|---|---|---|
| Channel shape | one 128-bit channel per pair of HBM3 channels, 9375 MT/s | 64-bit channel, two 32-bit pseudo-channels, 32 B burst = BL8, 6250 MT/s (new type `HBM3E`) | JESD238B.01: 64 DQ per channel, 256-bit prefetch per PC, BL8 |
| Scheduler window | Ramulator's `ReqBuffer::max_size = 32` per channel (a constant) | 256 | 22-SM stream: 382 GB/s at 32, 588 at 128, 621 at 256, 636 at 512. At 32, 74% of enqueue attempts were refused. Little's law gives ~100 entries |
| Banks | 16 per pseudo-channel, 4 groups | 32 per pseudo-channel, 8 groups of 4 | JESD238B.01 Table 4/5: 16 x (stack-ID count) banks per PC; a 24 Gb x 8-high stack has 32. At window 32: 382 -> 522 GB/s; 64 banks no further gain |
| Same-group read spacing | 4 model clocks (1.28 ns) | tCCDL = max(4 nCK, 2.5 ns) | JESD238B.01 Table 93. Under 2% |
| Channel interleave | one 64 B line per channel, in order | 1 KB per channel, channel and bank chosen together by a hash of the upper address bits | below |

**Interleave.** A 1 KB unit keeps a contiguous 1 KB in one row of one bank.
Without mixing, all streams land on one channel at a time (11-SM stream
425 -> 200 GB/s); mixing channel and bank separately used half the banks; a
joint mix (`(unit ^ hash(upper bits)) & mask`, a bijection per block) uses all
of them. The 1 KB granule was a study assumption based on an interpretation of the GPU driver. The hardware granule was unverified. Accel-Sim uses 256 B.

**22-SM stream, window 256, 32 banks, GB/s (peak 800; a real H200 reaches 90%).**

| Interleave | warp reads its own stream | CUDA block shape (item 2) |
|---|---|---|
| 64 B (stock mapping) | 660 | 493 |
| 256 B + joint mix | 643 | 706 |
| 1 KB + joint mix | 408 | 708 |

With that profile, the 22-SM stream reached 714–734 GB/s and the DXA copy reached 728 GB/s. The real-H200 90% figure above used the full chip.

**Not settled.** Row timings (tRCD, tRP, tRAS, tRC, tRRD, tFAW) are vendor
values, blank in the standard; the model uses 14/14/33/47/4/15 ns and the
sensitivity is not measured. Ramulator issues one command per clock per
channel while the standard has separate row and column buses; not measured.

**As PRs.** (a) `HBM3E` type and bank groups, (b) scheduler window (a
"Windowed" copy of the controller built by `third_party/Makefile`), (c)
interleave unit and mixing (`DramSim::Config::locate()`, shared by SimX and
rtlsim). Existing profiles keep their behaviour unless they opt in (checked
cycle-identical). The standard's PDF is licensed and must not be committed.

---

## 2. Streaming test with a CUDA-shaped access pattern

**Problem.** `bwstream` gave each warp its own contiguous stream. In a CUDA
kernel the warps of a 1024-thread block read neighbouring 128 B pieces at the
same moment and a warp's next load is 4 KB on. The two orders rank address
mappings oppositely (table in item 1).

**Change.** `-b W`: W one-warp CTAs share a slice as the warps of a W x 32
thread block would; `-b 1` is the old behaviour.

**Lesson.** In the own-stream shape, differencing two run lengths is invalid
(the stream spacing changes with the length): that produced the wrong
"87 / 105 / 109 GB/s" figures. In the block shape whole-run and differenced
values agree.

---

## 3. Decode GEMM test `gemm_block`

**What exists upstream.** `sgemm2_tcu`, `sgemm_tcu_wg`, `sgemm_tcu_wg_dxa` are
general GEMMs; at the decode shape (M = 16) they refuse M or take 30x longer
(20.0 M cycles on one SM against 0.66 M).

**Change.** The CTA's warps are laid along N and the weights staged a K chunk
at a time: `-s 0` by coalesced loads, `-s 1` by the DXA engine with `-d`
chunks outstanding. Later additions: two roles split by SM (`-b`), `-r`
rounds, `-o` one role alone, `-R` weight reuse for the compute role, and
per-role rates over the window in which both roles run (and over the steady
window after the first generation of CTAs).

**Baseline on `h200s`, GB/s per SM.**

| | 1 SM | 11 | 22 | Real H200 |
|---|---|---|---|---|
| loads | 15.9 | 15.0 | 14.2 | FP16 cuBLAS 16–20 (all SMs) |
| DXA depth 1 | 26.3 | 25.6 | 18.6 | |
| DXA depth 4 | 27.9 | 29.0 | 22.7 | FP8 TMA 29-35 (half the SMs), 19-21 (all) |

**Note.** A multiply of more than two tiles spills 24 loads and 24 stores per
K step: `mma_sync` pins 24 of the 32 FP registers.

---

## 4. DXA dispatch prefers an idle worker

**Problem.** A worker reports ready whenever its setup stage is free, whether
or not a transfer runs on it, and the dispatch takes the lowest-numbered ready
worker: a request waits behind worker 0's transfer while others idle.

**Change.** Idle workers first, in SimX and in the RTL (`VX_dxa_dispatch.sv`,
`VX_dxa_core.sv`, `VX_dxa_worker.sv`).

**Verified.** h200s, one SM, 8 workers, `bwstream_dxa -n8`: rtlsim 66,067 ->
60,307 cycles (-8.7%); SimX 61,767 -> 57,629 (-6.7%).

---

## 5. DXA engine on several memory ports

The engine has one of the socket's four L2 ports. One SM, GB/s: 3 workers 65;
4 workers with 1 / 2 / 4 ports 84 / 90 / 94.5; 8 workers with 1 port 101; 16
workers 111. A real H200 SM delivers about 101. Chosen: **8 workers, 1 port,
256 lines in flight**; more ports are not pursued.

---

## 6. Core limits that hold the compute roof

Register-only multiply-add kernel, 64 warps, issue width 4:

| Limit | Derived value on the H100 shapes | Set to | IPC |
|---|---|---|---|
| (stock) | | | 0.86 |
| FPU operations in flight per block, `VX_CFG_FPU_QUEUE_SIZE` | 2 | 16 | 2.18 |
| Operations between issue and a unit, `VX_CFG_DISPATCH_QUEUE_SIZE` | 4 | 8 | 2.96 |
| Register-file banks, `VX_CFG_NUM_GPR_BANKS` | 4 | 8 | 3.30 |

**rtlsim.** Stock 118,350 cycles (SimX 118,418); all three raised 35,006
(SimX 33,419): 3.4x in the RTL too.

For upstream: should the derivation of `FPU_QUEUE_SIZE` account for the FMA
latency, and should `h100`/`h200` carry the values.

---

## 7. Smaller findings (notes in `vortex-design-inefficiencies.md`)

- FP operations of one warp are serialized by the FCSR rule
  (`sim/simx/scoreboard.cpp`); no effect at 64 warps. Low priority. (Measured
  and in the RTL as well: now item 29.)
- The `memory: lat=` perf counter wraps on large runs.
- TLB reach: a decode GEMM over 128 MiB of weights needs `DTLB_SIZE` and
  `L2_TLB_MEGA_SIZE` of 256 with 2 MB pages, and `VORTEX_VM_MEGAPAGE_HEAP=1`
  (without it the run measures page walks).
- The debug build of SimX does not compile (`__assert` clash). (Both drivers:
  now item 28.)

---

## 8. DXA workers per SM scale with the number of SMs simulated (bug)

```
[dxa]
# Cluster-level DXA engine count, decoupled from cores/socket size.
VX_CFG_NUM_DXA_CORES = "expr: max(1, up($VX_CFG_NUM_CORES / 8))"
```

The formula dates from when the engines were a cluster-level pool (2026-02).
Commit `7d6950de5` (2026-07-11) moved the DXA core into every socket and did
not touch the formula, so the value is now the number of workers inside each
SM's DXA core, still derived from the total core count: 1 worker at 1-15
SMs, 2 at 16-23, 16 at 132 (**[corr. 2026-11-21]** earlier text said "1 at
1-8 SMs, 2 at 22"). An SM's TMA capacity depends on how many SMs the run has,
which breaks any SM-count scaling experiment; the comment and
`docs/designs/dxa_async_copy_multicast.md` describe a structure that no longer
exists. `VX_CFG_DXA_MAX_INFLIGHT` defaults to 8 beside it (8 -> 6.7 GB/s,
256 -> 90 GB/s).

**Proposed.** A per-socket count independent of `NUM_CORES`, and a corrected
comment.

**History of the misreading.** This fork's notes first called the DXA "a
cluster-level shared pool, Virgo-style" from the comment and formula alone.
Wrong: it has been per SM since July. Check the instantiation, not the comment.

---

## 9. SimX dcache: a younger store overtakes an older load of the same word (bug, wrong results)
- **Symptom**: `gemm_block` with 16 tiles (M=256), DXA staging: 1-30 of 262,144 outputs off by 1-3%, different ones as the code layout changes. Errors under the host check's 1% tolerance pass silently.
- **Cause** (`sim/simx/mem/cache.cpp`): a store that hits skips the MSHR chain at admission and is ordered only by an MSHR lookup at the pipe exit. An older same-word load that has left the chain for replay is invisible there, so the store merges first and the replayed load returns its data. Write-back caches have the same hole.
- **RTL**: orders at S0 (`creq_hit_order_hazard_st0`, `VX_cache_bank.sv:716-738`; `VX_cache_mshr.sv:524-538`). rtlsim passes `war_order` on the 16x16 write-back configuration (1,296,287 cycles; fixed SimX 1,295,606, 0.05% apart); the h200s-size rtlsim runs are still running.
- **How it was found**: a shadow checker in the LSU that replays every stack store in program order and compares each load: 8 bad lanes in 49.7 M checks before, 0 after. Cycle-level trace of one event in the agent report (bank 1, line 0x1fefc2b40, cycles 4,147,016–4,147,241).
- **Fix**: decide at admission like the RTL. First attempt (dab77b7f2) deferred at the exit and opened a new hole (a younger load could miss the deferred store's bytes) — caught by independent review and confirmed by a directed test; reworked in 51a4cce00.
- **Test** `tests/regression/war_order`: 30-point sweep, failures before / first fix / final: h200s 7 / 3 / 0; 16x16 write-back config 3 / 3 / 0. Does not fail on the default 4x4 config.
- **Effect on results**: one-tile kernels unchanged to the cycle (1,079,840 / 677,085); the runs of this study did not hit the hazard (cycle counts identical before and after).
- **Review follow-ups**: LR/SC reservation not invalidated by a write-through merge replay in `cache.cpp`; loads demote on any-word writes where the RTL is per word; `war_order` not in `ci/testcases`.

## 10. SimX dcache: forwarded fill replayed on a full response queue (bug, timing)
- RTL holds the fill-forward head when the bank's 2-entry core-response queue is full (`VX_cache_bank.sv:1356-1360`); SimX replayed it through the bank.
- rtlsim parity, `bwstream -n64 -b32`, h200s, 1 SM: rtlsim 20,570; SimX 25,824 (replay), 20,266 (hold).
- Effect, plain-load streaming, block shape: 51 -> 77 GB/s (1 SM), 202 -> 301 (4), 539 -> 730 (11 SMs, 91% of the memory peak; a real H200 fills 90% with half its SMs). GEMM and DXA copy unchanged.
- Found while chasing why 4 dcache banks seemed to limit an SM; two earlier explanations (bank count, 128 B bank visit) were wrong, and the "87 / 105 / 109 GB/s" figures were a measurement artifact (differencing two run lengths).
- The 2026-11-20 experiment (`cbc696a98`) used `VX_CFG_DCACHE_FWD_HOLD` to compare replay and hold. The fork removed the switch on 2026-11-27 when SimX began holding the fill until the response queue accepts it (item 76).

## 11. Runtime: device address aliases a command-processor host region (bug, crash or silent corruption)
- `sw/runtime/simx/vortex.cpp`: the CP address of a host region is the raw pointer, and the dram hooks route by "address inside a registered region", checking only the start. A device address can equal a heap pointer.
- Seen: one 42 MB upload on 1 core, chunk at 0x2070000 inside the command ring's allocation -> copied over the host heap -> segfault in `make_cp_hooks`. Without a crash: 64 KB missing from device memory, or host bytes in a download.
- Fix: tag host addresses with bit 62, check the whole range. simx and rtlsim fixed; foldsim and firesim have the same lookup.

## 12. DXA memory tag width (bug, RTL elaboration)
- The socket arbiter's tag was sized for the L1, texture and ray caches; the DXA had to fit. With `VX_CFG_DXA_MAX_INFLIGHT` 256 and 8 workers it does not, and the RTL fails to elaborate. Fix in `VX_gpu_pkg.sv` (`DXA_MEM_TAG_WIDTH` in the maximum) and a lint guard in `VX_dxa_gmem_req.sv`.

## 13. rtlsim stops at time 0 on H100-shaped profiles (bug, RTL/profile mismatch)
- `VX_tcu_bbuf.sv:100` asserts LMEM banks == B block words (32 at 32 threads); h100/h200 profiles set `VX_CFG_LMEM_NUM_BANKS=16` (8 B banks, the part's 32 x 4 B). SimX has no such check and keeps the whole physical row. Any rtlsim run with WGMMA on these profiles fails.

## 14. wgmma throughput (performance)
- The initial comparison divided 989.5 TFLOPS by 132 SMs and 1.98 GHz to get 3,786 FLOPs/clock/SM. Measurement M2 later established 4,096 per actual tensor-active SM clock. WMMA had a 2,048 roof and measured 1,923. WGMMA with FEDP2K measured about 340.
- Time per warpgroup multiply at 16 CTAs: 132 cycles, of which compute 16, A fetch 11, B fetch 19, CTA lockstep 41, block empty 45.
- Causes: one shared CTA-keyed B buffer (`VX_tcu_tbuf.sv`, `VX_tcu_lockstep.sv`), no prefetch, one 128 B/cycle port.
- Patch: per-block two-slot B buffer with prefetch (`VX_CFG_TCU_BBUF_ROWS`) and `VX_CFG_TCU_TBUF_PORTS`. At tile widths N=16 / N=64, the original design measured 341 / 328 FLOPs/cycle. With prefetch, 1 port measured 948 / 1,326; 2 ports 1,513 / 2,384; 4 ports 1,988 / 2,989.
- Operand bytes per clock for 4,096 FLOPs: 320 (64x16), 128 (64x64), 80 (Hopper m64n256k16); Vortex stops at N=64 (accumulators in 32 FP registers).
- `sgemm_tcu_wg` is not sped up (bound by staging).

## 15. FIFO L2 and co-running SMs (calibration)
- All caches default to FIFO replacement. A streaming SM pushes another SM's hot lines out of the shared L2 once per L2 fill.
- Co-run / solo, compute role: FIFO 0.83-0.98, pseudo-LRU 1.00-1.07 (real H200: 1.00). Solo workloads move at most 1.6% (stream at 11 SMs +2.7%).
- Set in `h200s` as a calibrated value (the part's policy is not published).

## 16. L1 dcache + shared memory (profile accuracy)
- Separate structures, each at full size: 256 KB + 228 KB = 484 KB per SM against the part's 256 KB configurable pool; same pattern in v100, a100, rtx5080 profiles. L1 at 32 KB: load-mode GEMM +1%, DXA-mode +9-18%.

## 17. Tensor memory engine: deeper B prefetch, A by bank rows (performance, design change)
- **Base**: `upstream/feature/tmem-dataflow` (three commits, 2026-11-15/16, not on `master`): a per-core tensor memory in the style of Blackwell's `tcgen05`. Accumulators live in tensor memory, so a tile can be N = 512 wide where FP registers stop at 64; one `tc.mma` uses all four blocks. wmma, the DXA and `gemm_block` run cycle-identical in a TMEM build; wgmma is excluded from it.
- **As is** (h200s, FEDP2K, one 128 B/cycle tile-buffer port, test `tmem_roof`): 976 / 1,296 / 1,587 / 1,789 FLOPs per clock per SM at N = 64 / 128 / 256 / 512, against a 4,096 engine roof. The initial H200 comparison used 3,786. M2 measures 4,096 at the tensor-active SM clock. The port carries 34 B/clock, so it is not the limit.
- **Cause**: a B block serves 2 compute cycles; the engine fetches one block ahead and a fetch takes 4 cycles, so the walk computes 2 cycles in every 4. A is read one row per request (64 reads per op where 16 bank rows carry the same bytes). Both are in the branch's RTL too (`VX_tcu_bbuf.sv` `pf_en`, `VX_tcu_abuf.sv`), read not run; whether the RTL turnaround is 3 or 4 cycles is not settled.
- **Change** (SimX only so far, both default to the branch's behaviour and keep its cycle counts): `VX_CFG_TCU_TMEM_B_AHEAD` (2: fetch two blocks ahead; +128 B of buffer, 256 -> 384 B) and `VX_CFG_TCU_TMEM_A_BANKROW`.

| N | as is | A by bank rows | B two ahead | both |
|---|---|---|---|---|
| 128 | 1,296 | 1,699 | 1,868 | 1,926 (issuer-bound; 2,849 unrolled) |
| 256 | 1,587 | 1,857 | 2,567 | 3,355 |
| 512 | 1,789 | 1,948 | 3,156 | 3,689 (3,684 without counters) |

- Depth 3 equals depth 2. Port traffic at the best point 62-65 B/clock: one port is enough. Remaining 7% at N = 512 is the per-op A fetch (18 of 276 cycles).
- **Not solved**: the branch's GEMM test stays at 1,292 -> 1,299 (staging by the DXA sets the pace, the engine sits empty 60% of the time). A lone issuing warp gives one `tc.mma` per ~128 cycles (11 cycles per ALU instruction), which binds below N = 256 unless the loop is unrolled.
- **Kind of change**: hardware design (engine control and one more buffer slot), not a kernel change and not a wider port. No size value of the profile changes.
- **Before sending**: the branch has to land upstream first; RTL counterpart of both knobs; rtlsim parity.

## 18. A barrier waits for the whole core's LSU to drain (design property, performance)
- **What**: `VX_wctl_unit.sv:185` holds a barrier at execute until every LSU block of the core is empty and the MMU idle (`bar_drain = is_bar && !((&lsu_sched_empty) && mmu_empty)`); SimX does the same (`sfu_unit.cpp`, `core_->lsu_drained()`). So a CTA's barrier waits for the outstanding loads of every other CTA on the SM, and the single SFU block is blocked behind it (the CSR read after each barrier as well). CUDA's `bar.sync` only orders the CTA's own shared-memory writes.
- **Effect**: with several CTAs per SM staging by loads, barriers release only at core-wide drain moments. If all CTAs start together they lock into step (262K cycles per walk); once staggered, some CTA nearly always has a miss outstanding and every barrier waits longer (about 300K). Runs switch between the two on their own: this was the unexplained "0.86" co-run loss. Per-warp work is the same in both states; all extra time is at barriers and in the SFU queue (+1,753 warp-cycles per chunk).
- **Which is honest**: random or staggered CTA starts always end slow. The decode baseline measured with all 16 CTAs launched together (15.9 GB/s per SM) is the lockstep figure; staggered it is 14.8.
- **Experiment** (`VX_BAR_DRAIN=warp` in SimX: a barrier waits for its own warp's requests only; results still pass): load-mode memory role 6.5-7.8 -> 11.6 B/cycle (x1.49 lockstep, x1.72 staggered), no state switching, decode baseline 22.5 GB/s per SM, co-run/solo 0.99. The experimental rate exceeded the measured H200 FP16 cuBLAS range of 16–20 GB/s per SM with all SMs active (about 52 with 8–14 SMs).
- **DXA mode is not affected** (one warp issues copies ahead; no per-warp load phase).
- **Status**: instrumentation and the experiment switch in `notes/bwco_instrumentation.patch`; nothing on the fork. A fix is a hardware change in RTL and SimX together; its timing cost is not measured.

## Status update 2026-11-21 (items 13, 17, 18 and new 19-21)
- **13 (rtlsim stopped on H100-shaped profiles with WGMMA)**: fixed on the fork (86143baa1): the B tile buffer follows the block geometry, not the LMEM bank count. At 32 threads / 16 banks rtlsim now passes WGMMA fp16 SS 92,712 (SimX 92,470), sparse 66,916 (66,492), FEDP2K RS 199,345 (201,187).
- **17 (tensor-memory fetch)**: both knobs are in the RTL as well (93a8adad4, 055e5d12d) and merged into the work branch (303d10c29). rtlsim vs SimX per op: 8 threads N=128 off 301.6/300.6, B ahead 2 175.6/174.6, both 151.6/150.6; 32 threads N=256 334.1/333.0, 208.1/207.0, 160.1/159.0. RTL B turnaround measured 4.0 cycles per block. Correction: B storage goes from 256 B to 640 B at 32 threads with depth 2 (the two original slots are kept and three full-row slots added), not +128 B; reusing the original slots would give 384 B. A found on the way: SimX did one `tc.cp` row per cycle, the RTL one per 3 cycles (fixed, 9fda5ab5c/888369783). Reviewed independently: no blocker; open: logic depth and area never measured (no tool here), perf baselines stale, sparse knob-on parity 3.8%.
- **18 (barrier drain)**: implemented as `VX_CFG_BAR_DRAIN_SCOPE` in RTL and SimX (9215d3f88, caa4fcd4d), merged (7658376d9). Scope 1: a stalling barrier waits for its own warp's requests plus stores in flight past the LSU. 16 cases cycle-identical at scope 0 in both simulators; scope 1 passes all, SimX/rtlsim within 0.0-1.4%. h200s: load-staged decode ~~15.8 -> 22.2~~ **[corr. 2026-11-21]** 15.08 -> 21.06 GB/s per SM (21.03 after the scope-1 fixes, ratio 1.40), the M=64 role's walk 1,395,242 -> 816,228 (~827 K after the fixes), no two-state behaviour. History: the core-wide drain came from f9c79bb40 (2026-05-29) to give CUDA `__syncthreads` semantics; a real H200 shows no dependence of a barrier on other CTAs' loads (E4). No test fails even with the drain removed, so the store terms are a structural safeguard, not a demonstrated fix.
- `h200s` now sets barrier scope 1, FEDP2K, tensor memory (1,024 columns), B ahead 2, A bank-row (dc9fdeef4).

## 19. New kernels on the tensor-memory engine (tests, not on the fork yet; `notes/gemm_tmem.patch`)
- `gemm_tmem` (compute-bound, M large, weights reused): 3,608 FLOPs per clock per SM over the multiply phase, 3,334 over the kernel (initial H200 estimate 3,786, measured 4,096 in M2); holds at 1/2/4 SMs; DRAM traffic 0.6% of an SM's fair share with reuse. Needs weights and activations packed by K step (2,557 with plain layouts).
- `gemm_tmem_decode` (memory-bound, M = 4/16/64, each weight byte read once): 82 GB/s per SM (gemm_block: 26-28; real decode on few SMs: 88-104). Bound by the shared-memory DMA port: one client per cycle, and a DXA worker writes one 64 B line per beat. Scaling 82 / 153 / 266 / 595 / 729 GB/s at 1 / 2 / 4 / 11 / 22 SMs (memory saturates between 10 and 22 SMs).

## 20. DXA and shared-memory port against the real part (calibration, in progress)
- Real H200, one SM: TMA 16 KB x 1/2/4/8 = 30/57/104/142 GB/s; 32 KB x 1/2/3/6 = 52/99/142/208; ceiling 210-219. Shared memory: reads 253, TMA writes 215, staged 157-170. Vortex: DXA copy tops out at 101-111 (one 64 B/clock gmem port), and the LMEM DMA port is exclusive between DXA writes and tile-buffer reads. Experiments running (ports, 128 B write beats, port arbitration, per-transfer cost).

## 21. What the real H200 measurements changed (study direction, not an upstream item)
- On 2026-11-21 one H200 SM reached about 210 GB/s. The earlier 100 GB/s result had four 16 KB transfers in flight. Software borrowing through thread-block clusters added no bandwidth. A GPC returned at most about 1.28 TB/s (roughly six SMs). Spreading 16 memory-bound SMs over eight GPCs gave 2.4× the packed bandwidth. The MPS results suggested packed placement.
- On the same 16 SMs in one GPC, a compute kernel launched first at instruction-level parallelism 4 with 8–32 FMA warps per SM. Across six memory-kernel variants, the memory job kept 0.6–6.7% of its solo rate and the compute job kept 98.5–100%. The earlier 0.6–22% range also came from synthetic FMA competition. In a separate cuBLAS GEMM co-run with 132 memory blocks, the memory job retained 63–78% of solo throughput and the GEMM retained 25%. [Placement and co-residency measurements, section C](tpc-placement-and-borrowing.md)

## Added 2026-11-21 afternoon (items 22-27)

### 22. A lone warp executes one instruction per ~11 cycles (design, old; performance)
- `hw/rtl/core/VX_warp_sched.sv` stalls a warp at every schedule until its instruction is decoded ("stall the warp until decode stage"), for every instruction, not only control flow. In the history since at least 2021 (b1eef0fb7 "warp scheduler optimization"; the comment since Vortex 2.0, c1e168fdb). SimX mirrors it.
- With 64 ready warps the core still reaches IPC ~3.3 of 4, so throughput tests do not show it. Anything paced by one warp does: a lone warp issuing `tc.mma` gives one per ~128 cycles; a producer warp issues one DXA transfer per 354-436 cycles (35-37 instructions per iteration), which capped one SM's copy at ~125 GB/s where a real H200 does 210; warps reading shared memory with loads reach 48-74 GB/s where the part does 251-253.
- Hopper/Blackwell-style kernels (one warp issuing TMA or tensor ops for the SM) depend on exactly this.
- **Why it stayed hidden**: in the kernels Vortex was built around, all 64 warps do the same work (each loads, each multiplies), so one warp's idle cycles are filled by the others and the SM issues 3.3 of 4 instructions per clock. In a Hopper-style kernel one producer warp issues the TMA requests (and in a Blackwell-style one a single thread issues the tensor ops) while the other warps wait for what it brings; nobody can fill that warp's idle cycles, so the SM runs at that one warp's pace.
- **Evidence**: with the DXA busy 96% of the time, 1.09 of its 8 workers were running on average; every stage from the DXA's memory port to the L2 banks, MSHRs and DRAM was idle; requests arrived one per ~436 cycles whatever the ring depth.
- **Direction of the fix**: GPUs have no branch predictor (ready warps fill the gap, divergence makes prediction a 32-bit mask problem, and squashing speculative state is expensive), so the fix is not speculation: classify the instruction as it is fetched and stall the warp only for the ones that can change its PC or thread mask (branches, jumps, tmc/split/join/predicate, wspawn, barrier, traps); for all others keep fetching at PC+4. Nothing is ever fetched wrongly, so no squash path is needed. To check: the classification fits the fetch timing; the stages after fetch accept several instructions of one warp; the C extension (PC+2) is excluded or handled; and the resulting per-warp rate does not exceed the real part's.
- In progress: per-warp instruction rate measured on a real H200, a stage-by-stage budget in Vortex, and a SimX prototype (keep fetching past instructions that are not control flow or mask changes; knob, default off). Unrolling the issuing loop is a kernel-side workaround (75 -> 100 B/clock on one case), not a fix.

### 23. SimX's L2 replays a forwarded fill on a full response queue; the RTL holds (as item 10, for the L2)
- Same `VX_cache_bank`; SimX wired the hold only for the dcache. The 2026-11-21 experiment (`462002754`) exposed the choice as `VX_CFG_L2_FWD_HOLD` and passed `VX_CFG_L2_CRSQ_SIZE` to the model. On 2026-11-27 the fork removed the switch because the RTL holds the forwarded fill until it can deliver a response (item 76). h200s: 11-SM stream 133,189 -> 130,691 cycles; decode GEMM 653,498 -> 635,151; with the DXA calibration set a deep copy point went 73.6 -> 85.3 B/clock. rtlsim parity not shown: the small multi-core runs never filled the queue.
- Seen on the way: `bwstream_dxa` on 4 cores (16x16, L2) takes 19,874 cycles in SimX and 18,321 on rtlsim (8.5% apart; 2 cores 3.2%), with either setting. Not explained.

### 24. DXA against the real part's copy curves (calibration; SimX knobs in `notes/dxa_lmem_calib.patch`)
- Real H200, one SM, GB/s: 16 KB x 1/2/4/8 = 30/57/104/142; 8 KB x 16 = 71; 32 KB x 1/2/3/6 = 52/99/142/208; 64 KB x 3 = 201; L2-resident 16 KB x 1/2/4 = 61/122/142, 32 KB x 1/2/3 = 95/183/211.
- Vortex today: 25/47/70/123; 97 (above the part); 32/61/87/125; 102; 37/64/80; 47/69/84.
- With the experimental set (2 gmem ports, 2 lines per worker per cycle, 512 lines in flight, shared-memory DMA budget 160 B/clock, 228-cycle issue interval per warp, capture buffer, L2 hold, 120-cycle start latency, unrolled issuing loop): 29/58/110/144; 72; 52/104/147/184; 162; 56/114/133; 92/184/188. 13 of 16 points within 10%, none more than 5% above.
- What each knob stands for: the worker's 64 B-per-cycle request/capture/write datapath is the RTL design (`VX_dxa_smem_wr.sv` holds one pending line), and its single capture slot head-of-line blocks the L2 response path; Vortex has no per-transfer issue cost (hence the 8 KB overshoot); the 120-cycle start latency compensates a missing SM-to-L2 network (warm 16 KB transfer: 571 cycles on the part, ~358 in Vortex) and should become link latency instead.
- Not yet RTL; to be redone after item 22.

### 25. The megapage heap leaves the first 2 MB on 4 KB pages
- `VORTEX_VM_MEGAPAGE_HEAP` maps from the heap start (0x10000) to the first 2 MB boundary with 4 KB pages (`vm.cpp` picks the leaf by alignment). A small buffer placed there walks every ~9 KB: 1,800 walks in a 4 MB copy (66.6 vs 75.2 B/clock). Workaround in the test: allocate past the first 2 MB.

### 26. SimX routed a tile-buffer word by comparing descriptor bases (bug, fixed 0c1054236)
- When an A row and B start at the same shared-memory address, B reads went to the A buffer and the run aborted with "TCU buffer miss". The RTL keeps separate A and B buffers.

### 27. The shared-memory DMA port is exclusive between DXA writes and tile-buffer reads
- One client per cycle (`local_mem.cpp` dma_fire; `VX_lmem_unit.sv`). A real SM does 215 GB/s of TMA writes, 253 of reads and 157-170 staged, i.e. the two overlap partly. In Vortex the decode kernel was bound by this port at 82 GB/s per SM; with a 160 B/clock budget it is engine-bound at 114. The budget value could not be checked against load-instruction consumers because of item 22.

## Added 2026-11-21 night (items 28-35; updates to 8, 18, 22, 23; what reproduces upstream)

### Update to 8 (DXA worker count)
- **[corr. 2026-11-21]** Workers per socket from `max(1, up(NUM_CORES / 8))`, where `/` is integer division and `up(x)` is "x, or 1 if 0" (`ci/gen_config.py`): 1 at 1-15 cores, 2 at 16-23, 3 at 24-31, 16 at 132. The list said "1 at 1-8" (source: `pr/notes/issue-dxa-worker-count.md`).
- `VX_CFG_DXA_MEM_PORTS` (`VX_config.toml:428` on upstream/master) is derived there and read nowhere (`git grep`; no reader under `hw/`, `sim/`, `sw/`, `ci/` or `profiles/`); the socket passes `GMEM_OUT_PORTS = 1` to its DXA core.

### Update to 18 (barrier scope 1): unconfirmed until `feature/bar-drain-fix` is verified and merged
- **Review findings**: the scope-1 store check stopped at the LSU adapter, so it did not cover stores still in the dcache flush unit's output buffer (`VX_mem_unit.sv:255-262`), in the socket dMMU under VM, or in the L1 link delay (`VX_socket.sv:221-237`); a load from another LSU block could overtake such a store (F2, medium, argued from code; `pr/notes/INDEX.md`). Also: no parity run had VM on; the description (config comment, profile, interface) said less than the code does; SimX counted reads and TCU requests in its scope-1 terms where the RTL did not (F1).
- **Fixes on `feature/bar-drain-fix`** (`git log feature/dxa-borrowing..feature/bar-drain-fix`; commit messages are "WIP", read from the diffs):
  - 9c99c5b34 (RTL + SimX): a scope-1 barrier waits for the whole path from the LSU to the dcache, i.e. a flush lane's request buffer (`VX_mem_unit` busy), this core's lanes of the socket dMMU and the link to the dcache (`dcache_path_drained` in `VX_core.sv`); the separate wait for every MMU of the socket (`mmu_empty`) is dropped from the scope-1 term.
  - f09e7c0c6 (SimX): tensor-unit metadata reads not yet taken into an LSU queue no longer hold a scope-1 barrier, as in the RTL.
  - 155190ece (docs): `VX_config.toml`, `VX_warp_ctl_if.sv`, `docs/designs/lsu_pipeline_design.md` (new table of where a request can still be held, and the sliced-crossbar caveat) and the `h200s` comment now say what the code does: the scope-1 terms are core-wide and count loads as well as stores.
  - New CI cases: `parity-vm-bar-vis-bar-warp` (VM on, 586fd3c41), `model_parity-wgmma-sparse-fullk-bar-warp` (7ab22fc33), `bar-vis-warp-scope-bank-stress` and `-link` (one-bank dcache with 4 MSHRs, with and without an 8-cycle L1 link; 4cb08bce4).
  - On the same branch, not barrier work: 4c5d609be (item 23's `L2_CRSQ_SIZE` assert), 1261d40da + 99a5a2168 (`sgemm_tcu_wg` with aliased A and B descriptors, the test for item 26), f6ab22bb4 (`gemm_block`'s idle role polls from one thread; `-o` needs the A extension), and WIP tests (`warp_rate`, `ldstream`, `smprobe`, `gemm_tmem*`, `bwstream` argument checks).
- **Consequence**: the `h200s` scope-1 figures (load-staged decode ~~15.8 -> 22.2~~ **[corr. 2026-11-21]** 15.08 -> 21.06 GB/s per SM, the M=64 walk 1,395,242 -> 816,228) are unconfirmed until that branch is verified, merged and `h200s` rerun. (Done: merged 18deea5da; see "Update to 18" in the late-night section below.) The upstream branch `pr/bar-drain-scope` (`pr/notes/bar-drain-scope.md`) was cut from the pre-review commits (its scope-1 term still includes the MMU) and its independent review did not run.

### Update to 22 (per-warp instruction rate): measured, prototyped
- **Real H200** (`gpu/warprate.cu`, `results_gpu/h200_warprate_summary.txt`): one warp issues up to ~1 instruction per cycle (independent FMA 1.07 cycles per instruction, independent integer 1.21); the SM reaches 4 per cycle (independent FMA, 8 or more warps: 4.00).
- **Vortex** (`tests/regression/warp_rate`, SimX `h200s`, 1 core, `results/wr_warp_rate/warp_rate_tables.txt`): independent integer 11.75 cycles per instruction (`int_ind4`; `int_ind8` 11.81), dependent integer 14.60, FMA 21.3-21.8 (item 29), a branch every instruction 23.99.
- **RTL and SimX agree cycle for cycle** on 52 small cases (13 kinds x 1/2/4/8 warps, 8 warps x 8 threads, issue width 4); at issue width 2 within ~0.2%.
- **Prototype `VX_CFG_FETCH_INFLIGHT`** (`notes/warp_rate.patch`, SimX only, default 1 = cycle- and register-hash-identical to base): a warp keeps up to N sequential fetches in flight, only when it is alone in its fetch slice (`fetch_alone`); a fetch past an instruction that changes the PC or mask is squashed (`fetch_squash`). Refused with the C extension (`#error`). At N = 4: `int_ind8` 11.81 -> 3.84 cycles per instruction, `int_ind4` 4.25, `br_every16` 5.49, `lds_own` 6.41; dependent chains unchanged (14.49); FMA only with item 29's knob (3.84). N = 8 with an 8-entry buffer: 3.75.
- **The "classify at fetch, no squash" direction** written above is bounded by the ~8-cycle icache round trip: the next fetch cannot start before the instruction is back to be classified. The prototype therefore fetches ahead and squashes.
- **RTL not written**; deferred until a research direction is chosen.

### Update to 23 (L2 forwarded-fill hold): parity result
- The RTL holds structurally (same `VX_cache_bank`), but SimX with hold=0 is numerically closer to rtlsim: 2 cores rtlsim 20,860 vs SimX 20,864 (hold 0) / 21,137 (hold 1); 4 cores 10,575 vs 10,978 / 11,179. The profile kept the default off for this 2026-11-21 measurement. The comparison did not identify why the absolute cycle error increased with hold enabled.
- Passing `VX_CFG_L2_CRSQ_SIZE` only armed an assert ("a deeper core-response queue is modeled under read merging only"; the L2 has no read merging). Fixed on `feature/bar-drain-fix` (4c5d609be: the queue takes `crsq_size` without read merging).

### 28. Debug builds fail on both drivers (bug, build)
- `sw/common/util.h:36` defines a macro `__assert`, which clashes with the `__assert` of glibc's `assert.h`; the debug build of SimX and of rtlsim does not compile. (Item 7 had it for SimX only.)
- Status: found, not fixed.

### 29. Every FP operation serialises on fflags (design, performance)
- `VX_decode.sv:628/636` marks every FP operation as writing the FCSR pseudo-register (`wr_xregs[XREG_0] = 1`, "most FP operations may set exception flags"), and `VX_scoreboard.sv:115/149/182` tracks it as a written register (in the busy mask, reserved at issue, checked against the in-use set). So each FP operation waits for the previous one to commit: one FP operation per ~21 cycles per warp, independent FMAs no faster than dependent ones (`fma_ind8` 21.57, `fma_dep` 21.27). The real H200 does 1.07 cycles per FMA for one warp. With 64 warps the core still reaches IPC 2.8-2.9, so throughput tests hide it (item 7's note).
- Prototype `VX_CFG_FFLAGS_ACCUM` (`notes/warp_rate.patch`, SimX scoreboard only, default 0): FP operations accumulate their flags instead of reserving the register; only instructions that read or write the FCSR wait. Measured together with `FETCH_INFLIGHT=4`: `fma_ind8` 21.47 -> 3.84 cycles per instruction, core IPC at 64 warps 2.76 -> 3.01. Not measured alone; RTL not written.

### 30. 16-byte loads unavailable at XLEN 64 (ISA / config limit)
- `sim/simx/decode.cpp:39`: `VX_CFG_EXT_LDST_WIDE_ENABLE` requires F with FLEN 32; the XLEN 64 builds have D, so FLEN is 64 and wide loads are off. The widest load is 8 B per thread, 256 B per warp instruction, against the part's 16 B per thread (512 B).
- Status: found; effect on load-staged kernels not measured.

### 31. SimX adds one register per direction on the DXA's socket memory path (SimX/RTL divergence, timing)
- `sim/simx/socket.cpp:235-251` binds a one-entry slice in each direction at the socket's memory port, behind which the socket arbiter registers both directions again; the RTL arbiter (`hw/rtl/VX_socket.sv:974-1005`, `mem_arb`, `REQ_OUT_BUF`/`RSP_OUT_BUF`) has one register each way. The L1 caches already discount it (`Cache::Config::mem_rsp_slice`); the DXA did not.
- Fix in `notes/dxa_mc_parity.patch` (`dxa_core.cpp`: a GMEM request enters the arbiter in its issue cycle, the response gets one cycle back on the way to the SMEM write). After it 1-2 cores are within 0.2% of rtlsim; 4-8 cores are still +4.8% / -3.4%.
- **Not applied yet**: one `h200s` point moves +20%, and its rtlsim reference run (`par_h2_dxa32_rtl`) is still running.

### 32. DXA perf counters: SimX sums all sockets, rtlsim reports socket 0 (SimX/RTL divergence, counters)
- `sim/simx/csr_unit.cpp:261-264` reads the cluster's DXA stats, which `cluster.cpp` sums over all sockets; rtlsim reports socket 0's only. On more than one socket the two drivers' DXA counters differ.
- Status: found.

### 33. SimX local memory slept with a packet in flight to it (bug, hang; fixed on fork fad1f31d7)
- `LocalMem` went to sleep when its engines were drained and no DMA input held a *delivered* packet (`empty()`). A packet reserved toward an input in the same cycle by a module that ticks first woke the unit before delivery; the unit ticked, found the input empty and slept again, and nothing woke it when the packet arrived. One DXA worker hid this (its next row re-armed the unit). With several workers the DMA channel filled in one cycle, every worker held its row, and the device stalled with all warps at their transfer barrier (h200q shape with `VX_CFG_NUM_DXA_CORES >= 2`, down to one core).
- Fix (`sim/simx/mem/local_mem.cpp`): the sleep test counts queued and in-flight packets on the DMA and request inputs (`size()`, as the cache does).
- Effect: runs without the DXA unchanged to the cycle (`sgemm_tcu`, `bwstream` on h200q); a DXA run that had recovered from lost wake-ups 0.14% shorter (2,532,751 -> 2,529,311, `bwstream_dxa`, four h200q cores, one worker).
- **Reproduces on upstream/master** (`pr/notes/INDEX.md`, results `results/pr_simx-lmem-wake_*`): SimX `sgemm2_dxa -n64 -t8 -m1` at 16 warps x 16 threads stalls (the run stops at the 100,000-cycle no-progress limit with every warp parked at one PC) with 2, 4 or 8 DXA workers on 1 core, with 4 workers on 4 cores, and at 16 cores with the default worker formula (2 workers); it passes with 1 worker. With the fix all pass: 309,094 / 311,340 / 307,346 / 97,692 / 42,206 cycles. rtlsim on master passes at 4 workers (311,222). Issue text (index, item 11): "simx: LocalMem can sleep past a packet reserved toward it in the same cycle, and the device stalls (its sleep test looks at delivered packets only)."
- Not explained: with the fix the 1-worker run changes slightly (308,369 -> 308,445); some 8x8 shapes also stall on master, fix side not run.
- Status: on fork; on the upstream side the fix is uncommitted in worktree `pr/simx-lmem-wake` (no commit, CI case or note).

### 34. LR/SC at large configurations is slow, not livelocked (behaviour)
- `tests/regression/amo -n1 -t lrsc_counter`, SimX `h200s` (`results/lrsc_*`); every run passes. Cycles:

| warps | 1 core | 2 | 4 | 8 | 22 |
|---|---|---|---|---|---|
| 4 | 247,089 | 494,689 | 929,864 | 1,805,495 | 5,170,288 |
| 16 | 3,259,085 | 6,519,617 | 13,094,833 | | |
| 64 | | 72,972,015 | | | |

- Linear in cores, about quadratic in warps (4 -> 16 warps: x13). Not an upstream item; recorded so the long runs are not mistaken for a hang.

### 35. upstream/master SimX does not build in a TCU configuration without WGMMA (bug, build)
- With `VX_CFG_EXT_TCU_ENABLE` and without `VX_CFG_TCU_WGMMA_ENABLE`: `sim/simx/tcu/tcu_unit.cpp:1239: 'class vortex::TcuUnit::Impl' has no member named 'decode_descs'`. eaea0c79a (#488) calls `decode_descs()` from the unguarded `Impl::wgmma()` but defines it inside the `#ifdef VX_CFG_TCU_WGMMA_ENABLE` block (lines 760-1129). Upstream's own non-WGMMA SimX TCU cases (e.g. `sgemm_tcu-1`) fail with it. Source: `pr/notes/tests-gemm-block.md` (Dependencies), seen in `results/pr_gb_fork_s0`; reported by three agents.
- The 2026-11-21 report recorded the failing upstream configuration at `ccf811e11`. In a separate XLEN64 FP16 control with WGMMA enabled, one core, eight threads, four warps and M/N/K = 16/256/512, SimX `gemm_block -s0 / -s1` passed in 430,708 / 270,675 cycles. The 4×4 rtlsim control passed in 269,498 / 192,420 cycles. The same-shape 4×4 SimX control and XLEN32 were untested. These are different configurations.

### What reproduces on plain upstream/master (from the upstream-PR effort, `pr/notes/INDEX.md`, wound down 2026-11-21 19:20)
The effort stopped on a change of priority: nothing was pushed, no PR or issue opened; 15 local branches `pr/*` off upstream/master ccf811e11, XLEN 64 only.
- **1 (DRAM)**: on the fork the SimX and rtlsim address maps agree at the defaults (both plain) and under `h200s` (both hashed, interleave 1024); they diverge only when `MEM_BLOCK_SIZE` is set below 64 (SimX takes the hashed map, rtlsim the plain one; review finding F2 on `pr/dram-interleave`). `SCHED_WINDOW=0` is accepted and hangs; the defaults use 32 and `h200s` 256, so no study result is affected. Static reading, not run.
- **2 (`bwstream -b`)**: `bwstream` and `bwstream_dxa` do not exist upstream; the PR (`pr/tests-bwstream`) adds both tests whole.
- **4 (DXA dispatch)**: on upstream's own tests the effect is small: rtlsim `sgemm2_dxa -n32` 203,317 -> 202,352 (-0.5%) at 4 and 8 workers; `dxa_copy` and `dxa_copy_mcast` unchanged. The -8.7% above was `bwstream_dxa -n8` on the fork's profile.
- **9 (dcache ordering)**: `war_order` fails on master at 35 of 60 sweep points (16x16 write-back 8/12, 16x16 behind an L2 4/12, 64x32 write-back 11/12, 64x32 behind an L2 12/12), none at the default 4x4; 0 with the fix.
- **11 (host address alias)**: new `tests/runtime/test_host_alias` segfaults 5/5 on simx (non-PIE, ASLR off); passes built PIE.
- **12 (DXA tag width)**: rtlsim does not elaborate at large worker x in-flight settings.
- **13 (B-buffer geometry)**: rtlsim stops with WGMMA at 16 threads / 8 banks and at 32 / 16.
- **26 (tile-buffer routing)**: reproduces on master with the test on `pr/simx-tbuf-route`.
- **33 (LocalMem wake)**: reproduces (above).

## Added 2026-11-21 late night (item 36; updates to 18, 22, 29, 31; plain-load calibration; measurement note M1)

### Update to 18 (barrier scope 1): the fixes are merged (18deea5da)
Sources: `git log 325ac78fb..18deea5da` (commit messages quoted below by hash).
- **What scope 1 waits for after the fix** (48c3dc8c9, f23ec2438, 6c8c7cc90): only the pending-instruction term is per warp. The "sent" and "landed" terms are core-wide and see loads as well as stores: requests still queued in any LSU block, and requests on their way to the data cache. The way to the cache now includes the request buffer of a flush lane's `VX_dcr_flush` arbiter, this core's lanes of the socket dMMU (VM) and the request side of the L1 link (`L1_LINK_LATENCY != 0`). Only reads waiting at the caches and memory no longer hold the barrier. The socket-wide `mmu_empty` (every core's loads and instruction fetches) is dropped from the scope-1 term. Local memory counts stores only; the link term counts requests only (6c8c7cc90: before it, the RTL also waited for other warps' load responses crossing the link back). SimX: a tensor-unit metadata read not yet taken into the LSU queue no longer holds the barrier, as in the RTL (d1d86fdcb). No flops added; scope 0 does not read these terms and is unchanged (demo 6,410/6,423, `sgemm2` 136,850/136,575, `bar_vis` 33,309/30,702 SimX/rtlsim, identical before and after).
- **What the core-wide terms still cost** (SimX, per-barrier wait recording, f23ec2438): decode on 1 core with 16 CTAs, mean 29.4 cycles per barrier, p99 595 (5% of it waiting for the warp's own instructions); the M=64 co-run's compute-bound core, mean 171, p99 2,981. That is about 30 cycles against about 3,000 between a warp's barriers in the decode (171 against about 13,000 on the compute core), about 1% of a walk. Store-only terms (store counts on every buffer of the path) are not done.
- **Parity cases added (SimX / rtlsim, cycles)**:

| Case | What it covers | SimX | rtlsim |
|---|---|---|---|
| `parity-vm-bar-vis-bar-warp` (6e135afd8) | VM on, two LSU blocks, megapage heap, odd CTAs streaming through the dcache MMU | 32,155 | 31,944 (+0.7%) |
| `parity-bar-vis-bar-warp-link` (02960b890) | `L1_LINK_LATENCY=8` | 30,860 | 30,876 |
| `bar_vis` at scope 1, one-bank dcache with 4 MSHRs, `-r64 -s1 -d0` (ccc0bcdc0) | back-pressured bank | 44,613 | 43,713 |
| the same with an 8-cycle link (ccc0bcdc0; after 6c8c7cc90) | bank + link | 45,934; 46,247 | 45,237; 45,231 |
| `model_parity-wgmma-sparse-fullk-bar-warp` (e30d82137) | sparse WGMMA (metadata reads share the LSU queue) | 595,714 | 599,084 (-0.6%) |

  The one-bank + link case was the one the old RTL condition missed: rtlsim 38,228 -> 45,237 with 48c3dc8c9 (from +20% against SimX to +1.5%).
- **A stale read could not be provoked on rtlsim before the fix** (48c3dc8c9): a directed attempt (a 1-bank dcache with 4 MSHRs back-pressuring the stores, also with link 8 + VM and with a dcache shared by two cores) opened the window, 131-1,643 cycles with a store at the flush lane's head while the old term reported it landed, but no barrier passed inside it in 1,024-2,048 barriers, and every run read the right values: the same back-pressure keeps other requests queued in the LSU, which the core-wide "sent" term waits for. The back-pressure cases are therefore regression checks, not detectors (ccc0bcdc0).
- **Remaining limitations, documented, not covered** (`docs/designs/lsu_pipeline_design.md` 5.4, 3840b80ba): a request already accepted by a sliced dcache request crossbar (fan-in > 1.5 x `MAX_FANOUT`) can still be overtaken there, and a shared dcache's core arbiter (one buffered `VX_mem_bus_arb` per lane in `VX_cache_cluster`) holds requests of different ports apart after accepting them. Both can reorder ports after the dcache's acceptance; the release-to-load path covers them only while the bank keeps up. The same holds at scope 0.
- **[corr. 2026-11-21] Decode figure**: scope 0 -> 1 on `h200s` is **15.08 -> 21.06 GB/s per SM (21.03 after the fixes; ratio 1.40)**, not "15.8 -> 22.2"; the M=64 role's walk 1,395,242 -> 816,228 becomes **~827 K** after the fixes (`open-threads.md`, 22:40). 1-core decode (`gemm_block -m16 -n8192 -k4096 -s0`): 6,310,272 -> 6,268,293 cycles with 48c3dc8c9.
- **Scope 2 was not built.** It was proposed in the load-calibration copy (`notes/ld_calib.patch`: a barrier waits only for its own warp's stores) because there `smprobe` with load-streaming neighbours did not finish at scope 1 (`results/ld_p1_k0n1`, `ld_p1_k1n1`: the log ends with the driver reporting that nothing executes; two scope-2 cells there, `ld_q2_k0n2`, `ld_q2_k1n2`, did not finish either). The starvation came from changes in that copy and did not reproduce on the work branch: `smprobe` finishes every cell on SimX and rtlsim. The table below is built from the raw runs (`results/barfix_sm_*`, `barfix_smr_*`, `barfix_smm_*`, copy `src_barfix_v5`); neither `open-threads.md` nor the merge's commit messages carry one. Probe iteration time, median cycles; all runs PASSED.

  SimX, `h200s`, 1 core, 16 CTAs, 200 iterations:

| probe (`-k`) | neighbours (`-n`) | scope 0 | scope 1 |
|---|---|---|---|
| shared memory + barrier (0) | idle (0) | 290 | 292 |
| | streaming loads (1) | 2,971 | 1,892 |
| | loads and barriers (2) | 7,962 | 1,580 |
| barrier only (1) | idle | 250 | 250 |
| | streaming loads | 1,397 | 1,125 |
| | loads and barriers | 7,232 | 1,487 |
| shared memory only (2) | idle | 260 | 260 |
| | streaming loads | 1,329 | 1,346 |
| | loads and barriers | 717 | 846 |

  rtlsim / SimX, 50 iterations, issue width 2: 16 warps x 16 threads, 2 CTAs (`-c2`): scope 0 probe 0 idle 264 / 259, probe 0 loads 390 / 400, probe 1 loads 333 / 254; scope 1 262 / 256, 293 / 287, 250 / 246. 32 warps x 16 threads, 4 CTAs (`-c4`): scope 0 probe 0 loads 509 / 503, probe 1 loads 460 / 278; scope 1 364 / 351, 327 / 338.

### Update to 22 (per-warp instruction rate): pipelined sequential fetch in RTL and SimX (`feature/warp-rate`, not merged, review pending)
Sources: `git log feature/dxa-borrowing..feature/warp-rate` (2f156bfc1, d434c1fb6, 1306fef6d, ea56a3ae3, 4c0cf2c81, 299df630b).
- **Design** (4c0cf2c81): with `VX_CFG_FETCH_INFLIGHT = N > 1` (a power of two, C extension off) a warp that is the only runnable warp of its frontend slice is picked again while it has fewer than N fetches between pick and decode, a free instruction-buffer slot, no squash to drain and, under VM, a next fetch in the page of its last one. Fetch is sequential (PC+4), several fetches in flight; there is no prediction. Decode checks each response as it arrives: a stalling instruction (control flow or a thread-mask change) is taken, squashes what was fetched behind it and stalls the warp, so fetch stops at a branch; a response of an older stream, or one that overtook an older fetch of its warp, is dropped (the latter restarts the stream at the overtaken fetch). RTL: per-warp in-flight count, run position, run, stream and drain bits in `VX_warp_sched`; `VX_fetch` tags icache requests {warp, position} with N tag entries per warp; checks in `VX_decode`. At N = 1 every added term is a generate branch tied to a constant (today's request tag, tag store, buffers and pick set). SimX mirrors it stage by stage and replaces the prototype's epoch.
- **Verified**: rtlsim vs SimX, 8 warps x 8 threads, issue width 4, N = 4, `FFLAGS_ACCUM=1`, `warp_rate` 13 classes x 1/2/4/8 warps: **49 of 52 rows equal to the cycle, the other 3 within 0.05%**; one warp `int_ind8` 1,379 -> 402 cycles per 128 instructions, `fma_ind8` 2,682 -> 939, `br_every1` 2,425 -> 2,397. SimX at the defaults equals its parent on all 52 rows. Test `fetch_squash` (299df630b) checks that nothing fetched on a wrong path executes (taken branches, jal/jalr, not-taken branches, back-to-back branches, a fetch overtaking an older one, FP flag access, a barrier); `model_parity` cases run `warp_rate` with both knobs on. Logic depth not measured.
- **Variants compared** at `h200s`, one warp, cycles per instruction (SimX; `results/wrr_dev/h200s_def_w1.txt`, `x_a1_w1.txt`, `x_b4_w1.txt`, `h200s_k4f_w1.txt`; H200 from `results_gpu/h200_warprate_summary.txt`). A = one fetch in flight, released at predecode; B = fetch a block of 4 words; C = N = 4 fetches in flight (chosen):

| class | today | A | B | C | H200 |
|---|---|---|---|---|---|
| `int_ind8` | 11.81 | 10.82 | 3.86 | 3.84 | 1.21 |
| `fma_ind8` | 21.57 | 10.82 | 3.58 | 3.84 | 1.07 |
| `br_every4` | 14.87 | 14.12 | 9.07 | 8.85 | 3.88 |
| `br_every16` | 12.65 | 11.72 | 5.55 | 5.49 | 2.13 |
| `br_every1` | 23.99 | 23.98 | 23.91 | 23.71 | 10.78 |
| `lds_own` | 11.64 | 10.65 | 6.35 | 6.41 | 3.27 |
| `sts_own` | 11.88 | 10.90 | 6.58 | 6.58 | 3.98 |

  A saves about one cycle; B and C are close, C was chosen. With C the **next per-warp limit is the issue path, ~3.8 cycles per instruction** against the part's 1.2.
- **Real-H200 evidence for "stop at a branch, no prediction"** (`results_gpu/h200_warprate_nottaken.txt`, source `gpu/warprate_nt_gen.py`): a not-taken conditional branch costs about what a taken one does (taken forward branch 11.4-12.1 cycles over the branch-free loop; a not-taken loop back-edge within 1-6 cycles of a taken one); with the same code, alternating and LFSR-random outcomes cost the linear mix of always and never taken (within 0.5%): no sign of a branch predictor or of any history effect.
- **Status**: not merged into `feature/dxa-borrowing`; review pending. Item 36 is a SimX fix found on the way.

### Update to 29 (fflags): `VX_CFG_FFLAGS_ACCUM` in RTL and SimX (`feature/warp-rate`, not merged, review pending)
- ea56a3ae3 (SimX prototype 1306fef6d): the FP exception flags get a scoreboard slot of their own (`XREG_FFLAGS`, a third xreg bit). An FP operation is counted while outstanding and does not reserve the slot, so a warp's FP operations no longer issue one at a time; a CSR access of fflags or fcsr waits for the count to reach zero and reserves the slot if it writes; an FP operation waits for that reservation. TCU metadata loads keep `XREG_0`/`XREG_1`, so with the knob they no longer wait for FP operations. At 0 the logic is today's; added state at 1: an 8-bit counter per warp and one xreg bit through the issue and commit payloads.
- rtlsim = SimX in every row (8 warps x 8 threads, issue width 4, `warp_rate`, cycles per iteration, one warp / 8 warps): defaults `fma_ind8` 2,686.38 / 2,681.62; with the knob `fma_ind4` 1,382.38 / 1,833.25, `fma_ind8` 1,387.88 / 1,838.62, `fma_dep` 2,611.00 / 2,606.50 (a dependent chain is unchanged). With pipelined fetch at `h200s`, `fma_ind8` 3.84 cycles per instruction (table above). Logic depth not measured. Not merged; review pending.

### Update to 31 (DXA socket-path register): the rtlsim reference
- `h200s`, `bwstream_dxa -e4096 -n32 -g16 -d4` (`results/par_h2_dxa32_rtl`, `par_chk_dxa_head`, `par_chk_dxa_fix`): **rtlsim 201,583 cycles; SimX today 182,421 (-9.5%); with the patch 219,161 (+8.7%)**. At `-n8` (`par_h2_dxa8_head`, `_fix`): rtlsim 60,307, SimX today 53,786, with the patch 58,201.
- Conclusion: the patch fixes a real one-cycle difference, but a second, depth-dependent difference remains, so the patch alone moves SimX from one side of rtlsim to the other. Not applied.

### 36. SimX freed a warp's instruction-buffer slot one cycle later than RTL `VX_ibuffer` (SimX/RTL divergence, timing)
- When an instruction arrives with its warp's buffer and staging register empty, `VX_ibuffer` pops it into the staging register in the cycle it arrives, so its buffer slot is free in that cycle; SimX freed the slot a cycle later.
- Invisible with one fetch in flight per warp (the slot count never reached the limit that way, so defaults do not move); with four fetches in flight it cost 8%.
- Fixed in SimX on `feature/warp-rate` in 4c0cf2c81, together with item 22's fetch; not merged.

## Added 2026-11-22 (items 37-50; updates to 9, 18, 22, 27, 28, the plain-load comparison; measurement note M2)
Sources: `open-threads.md` ("Update 2026-11-22"), `simx-perf.md` sections 8-15, `sm-rate.md` (interim), `h200-wgmma-width.md`, `results/wl_pf2_table.txt`, and the commit messages quoted by hash. Work branch: pushed head d1e537603; local, waiting for h200s-size rtlsim references: 4001ed275, 602af5c84, 0c75a1dcd.

### Update to 9 (dcache ordering): CI case
- `war_order` now has a CI case on both models at 16 warps x 16 threads with a write-back dcache (0c75a1dcd, local, not pushed): SimX 1,295,606 cycles, rtlsim 1,296,287. The h200s-size rtlsim run is still owed.

### Update to 18 (barrier scope 1): `bar_vis` is not a parity yardstick at the h200s size
- The h200s-size `bar_vis` cycle count depends on a cache-capacity regime, not on the barrier path (item 41). At the final profile settings with the two SimX fixes of item 40, small shapes agree within 0.62% (rtlsim / SimX): 16 warps x 32 threads, scope 0 42,518 / 42,698, scope 1 33,597 / 33,536; 8 warps x 32 threads 43,747 / 43,477; with VM 45,122 / 45,022.

### Update to 22 (per-warp instruction rate): on the work branch; the next limits
- `VX_CFG_FETCH_INFLIGHT` and `VX_CFG_FFLAGS_ACCUM` (items 22, 29) and the instruction-buffer fix (item 36) are on `feature/dxa-borrowing` (4c0cf2c81 is an ancestor of the pushed head d1e537603), and `h200s` sets `FETCH_INFLIGHT=4`, `FFLAGS_ACCUM=1`. The tables that still say "not merged" for 22, 29 and 36 are superseded.
- What was found behind it on the per-warp path: an empty cycle between instructions in the lane dispatch and three registers in the front end (item 39), and two SimX differences that show only with a unit narrower than the warp (item 40).
- One warp at `h200s`, cycles per instruction (`results/wl_pf2_table.txt`, columns before / the three front-end knobs at 0 / plus the ALU bit; H200 in brackets): `int_ind8` 3.83 / 3.79 / 3.06 (1.21); `fma_ind8` 3.66 / 3.41 / 3.41 (1.07); `br_every1` 22.88 / 19.91 / 19.90 (10.78); `int_dep` 14.49 / 13.48 / 13.47 (4.84); `lds_own` 6.35 / 6.02 / 5.83 (3.27).

### Update to 27 (shared-memory DMA port): `VX_CFG_LMEM_TCU_RDPORT`, merged (bd1ca451d, 73b994588, bb5d16d87)
- **What**: the tensor core's shared-memory operand reads and the DXA's writes took turns on the local memory's one DMA port, on the banks' read/write port, so a byte the DXA stages and the tensor core reads crossed that port twice. With several LSU blocks each bank is a `VX_1rw1r_ram` whose read-only port served the second LSU read engine alone. With the knob at 1 the tensor core's row reads use that read-only port and the DMA port carries the DXA's writes only. Default 0 is the old structure. RTL and SimX; the build refuses the knob with one LSU block.
- **Kind**: calibration knob with a structural change behind it. The earlier SimX-only experiment (a 160 B/clock budget on the one port) stays in `dxa_lmem_calib.patch` and is not on the fork.
- **Evidence**: `gemm_tmem_decode` on one SM 1,633,486 -> 1,324,983 cycles (81.5 -> 100.5 GB/s); after it the kernel is bound by the DXA's supply (item 44). `h200s` sets it (bb5d16d87).
- **Left**: the rule that bounds a row read's wait behind an atomic or a write to its row has no failing test (it needs a bench on the local memory unit); logic depth not measured.

### Update to 28 (debug builds): no SimX build without NDEBUG compiles
- Confirmed again on the work branch: every SimX build without `-DNDEBUG` (`DEBUG=1`) fails. `sw/common/util.h` defines a 2-argument `__assert` macro, and glibc's `<assert.h>`, re-included through `<cassert>` in `sim/common/simobject.h` after `util.h`, declares a 3-argument `__assert`. Still not fixed.

### Update to the plain-load comparison
- Like for like (128 KB in flight) a simulated SM streams plain loads at 70 B/clock against the part's ~110. The earlier "79 vs 218 GB/s" comparison used different in-flight depths (`sm-rate.md`: the `bwstream` shape holds 32 KB in flight, the part's 218 GB/s kernel 128 KB).

### 37. The host runtime stub `libvortex.so` was not rebuilt when CONFIGS change (bug, build; wrong cycle counts under VM; fixed d1e537603)
- **What**: `make software` built `sw/runtime/libvortex.so` once and nothing rebuilt it for `--profile` or another CONFIGS: the stub's Makefile listed only its sources and headers as prerequisites (84c36cefc). The stub is not configuration-neutral: built with `VX_CFG_VM_ENABLE` it reserves a 256 MB pinned slab (`sw/runtime/common/device.cpp:38`), so a default-built stub puts every buffer 256 MB lower. A direct `ci/blackbox.sh --profile=h200s` after a default `make software` therefore ran the h200s machine with a runtime compiled for the default one; `run_point.sbatch`, which exports PROFILE for the whole job, always produced the consistent kind.
- **Effect**: same instructions, different cycles. `h200s`, SimX, stale stub / rebuilt: `bar_vis` 165,633 / 154,182; `bwstream` one SM 156,327 / 107,249 (-31%); `gemm_block` 665,219 / 665,514. Only VM configurations are affected; the `-D` parity sweeps without VM were not.
- **Fix** (84c36cefc, merge d1e537603, pushed): the stub keeps a flag stamp like the other runtime libraries and rebuilds when its CONFIGS change.
- **Wrong explanations on the way** (all discarded): the source copy, the PERF flag, stale objects, the kernel library, the config header. `simx-perf.md` sections 12 and 13 record two of them as they were believed.
- **Not traced**: why a 256 MB shift of the buffers costs 7-31% of the cycles.

### 38. The kernel library's CTA entry has the same missing stamp for OpenCL/HIP apps (bug, build; open)
- OpenCL and HIP apps link the kernel library's CTA entry (`sw/kernel`), which is built once by `make software` under whatever PROFILE and CONFIGS are in the environment and still has no flag stamp. Regression apps assemble `vx_start.S` themselves and are not affected (84c36cefc). Example of what differs: a default-built library lacks the `VX_CFG_VM_ENABLE` satp write in `__vx_cta_entry` (`simx-perf.md` section 13).
- Status: found, not fixed. Until it is, export PROFILE before `configure` and `make software`.

### 39. An empty cycle between instructions in the lane dispatch, and three front-end registers without a function (design, performance; knobs merged 447824a88, default = old timing)
- **Lane dispatch**: a unit narrower than the warp sends an instruction as NUM_THREADS / lanes packets through a registered packet iterator. The instruction leaves its dispatch queue as its last packet leaves the register, the register is cleared in that cycle, and the next instruction's first packet enters a cycle later: a 32-thread warp on a 16-lane ALU issues one instruction per 3 cycles, not 2 (e4e42e75a).
- **Front end**: a fetch pick crosses two 2-entry registered buffers back to back (the warp scheduler's and the fetch unit's); frontend slice 0's icache port goes through the flush injector's arbiter, which registers the request once more, a cycle the other slices do not have; and with more than one operand collector per issue slice their merge registers its output behind each collector's own registered output (c26288cd9, 7d72fe655, 1b66cbad8).
- **Knobs** (RTL + SimX, each default keeps today's timing): `VX_CFG_LANE_DISPATCH_GAPLESS` (bits: 1 ALU, 2 LSU, 4 SFU, 8 FPU, 16 TCU), `VX_CFG_FETCH_REQ_BUF`, `VX_CFG_FLUSH_REQ_BUF`, `VX_CFG_OPC_MERGE_BUF`.
- **`h200s`** (local commits, not pushed): 4001ed275 sets the three buffers to 0; 602af5c84 sets `LANE_DISPATCH_GAPLESS=1` (the ALU bit only; the LSU bit waits for item 40).
- **Effect**, SimX, one SM, d1e537603 -> 4001ed275 -> 602af5c84: `bar_vis` 154,182 / 152,601 / 146,121; `fetch_squash` 10,495 / 10,074 / 10,016; `gemm_block` (`-m16 -n1024 -k4096 -s1`, MTILES=1) 665,514 / 632,810 / 574,100; `gemm_tmem_decode` (`-m16 -n8192 -k4096`) 1,324,983 / 1,322,752 / 1,319,938; `bwstream` (`-n2048 -u4 -b32`) 409,346 / 410,006 / 419,474 (slower, unexplained). One warp's taken branch 22.9 -> 19.9 cycles with the three buffers at 0 (H200: 10.8-12). With the ALU bit the load stream at 128 KB in flight goes from 76 to 106 GB/s on one SM (H200: 116). Full before/after table, 277 points: `results/wl_pf2_table.txt`.
- **Accepted overshoot**: with the ALU bit, branch-dense code with the SM full (64 warps, a branch in every instruction) runs at 1.77 instructions per cycle against the part's 1.16 measured with a 12.4 KB loop (1.23 without the bit). The user accepted this on 2026-11-22 for the study's branch-sparse workloads; the profile's sources text records it.
- **Preliminary, real H200** (`results_gpu/h200_brcap_*`): the 1.16 saturation depends on code size. A 32-branch loop of 3.2 KB reaches 1.70 branches per clock at 64 warps, so it looks like an instruction-cache capacity effect with many warps, not a branch limit. A footprint sweep is queued; until it is in, the "overshoot" above is against a number that may not be a limit.
- **Left**: h200s-size rtlsim references for the two profile commits; logic depth of every knob.
- **[2026-11-25] Wording superseded**: there is no rule that the model must not run faster than the part; the aim is to match it, and a difference of either sign is the same kind of error. "Accepted overshoot" above is a known gap for large branch-dense loops (M3: the part's rate falls with code size, the model has no such effect); the `h200s` sources text states it as a gap.

### 40. SimX's LSU input holds 2 packets where the RTL holds 3, and SimX couples lane-dispatch blocks (SimX/RTL divergence, timing; fixes on `feature/lane-parity-r`, not merged)
- Both show only when a warp is split into packets (a unit narrower than the warp), so the full-width shapes used for most parity runs did not see them.
- **(a) LSU input capacity** (136393828): a packet reaches an LSU block through the iterator's packet register and the lane-dispatch skid buffer, three entries in all. SimX models both as the unit's input channel but gave it the skid buffer's two entries: two credits over a three-cycle loop, so the LSU took two packets in three cycles where the RTL takes one per cycle. A 32-thread store or load on 8 lanes took 6 cycles instead of 5. rtlsim / SimX before / after, `warp_rate`, cycles per iteration, 8 warps x 32 threads at the h200s unit shape: `sts_own` one warp 727.50 / 849.75 / 727.50, `lds_nouse` one warp 748.00 / 866.50 / 748.00.
- **(b) Lane-dispatch block coupling** (5dd6109de): with one block per issue slot the RTL has no batch select and each block starts its next instruction once its last packet has left. SimX marked a finished block as done for the batch and cleared the mark only when every block of the unit had finished, so a block that was ahead waited for the slowest. rtlsim / SimX before / after, 16 warps x 32 threads: `int_ind8` 16 warps 1723.50 / 1802.50 / 1723.50; `int_dep` 16 warps 1788.00 / 1800.50 / 1788.00. Two rows stay open after the fix (`lds_own` 16 warps 4282.50 / 4259.00 / 4235.25; `br_every16` 8 warps at the h200s unit shape 1251.75 / 1235.75 / 1244.00).
- Full-width shapes do not move with either fix (SimX, to the cycle).
- Status: the branch (both fixes and parity cases for 32-thread warps on narrower ALU and LSU) is being rebased onto 602af5c84.

### 41. `bar_vis` is bistable at the dcache capacity boundary (test design; measurement caveat)
- Its noise CTAs read the same lines two iterations apart, and the dcache holds exactly the ~256 lines filled in between. The second touch hits or misses depending on a one-or-two-iteration skew between CTAs, and a one-cycle difference anywhere selects the regime.
- h200s-size SimX ranges 127k-165k cycles across fix and knob combinations, with no relation to the latency removed. One case (46c1dbadf): rtlsim 48,792 / SimX 44,931 cycles (7.9%) with 16,246 / 12,523 lines read from DRAM, although DRAM serves both at the same rate.
- **Consequence**: do not use its cycle count as a parity yardstick. A parity case off the boundary was added on `feature/lane-parity-r` (46c1dbadf): 8 warps x 32 threads at the h200s unit shape, rtlsim / SimX 43,747 / 43,477 cycles (-0.62%), 16,480 / 16,477 DRAM reads.

### 42. Two one-cycle differences between SimX and RTL on the dcache miss path (SimX/RTL divergence, timing; open)
- Found while closing the lane-shape parity (item 40's "(c)"): one at the lookup stage, and miss-to-fill 34 vs 35 cycles. Being pinned in the RTL; no fix yet.

### 43. Shared-memory stores: one 8-lane block request per cycle (design inefficiency; diagnosed, not fixed; `sm-rate.md`, interim)
- The local-memory unit takes one LSU block's request (8 lanes) per cycle for writes and two (16 lanes) for reads: writes use the first engine alone, and the read-only second engine takes nothing while a write waits. Measured at 64 warps: 4.02 cycles per 32-thread store, 2.02 per load. The part does 1.02 stores per clock.
- 4-byte-spaced stores take 12 cycles per instruction: two lanes writing the two halves of one 8-byte bank word count as a conflict and need an extra pass.
- With 16 LSU lanes the same stores take 2.02 cycles (6.0 for the 4-byte-spaced ones); with 32 LMEM banks nothing changes, so the banks are not the limit.
- **[2026-11-25] Superseded by items 52 and 61**: `h200s` now stores and loads up to one bank row per clock (4-byte stores and loads 0.98 per clock at 64 warps; part 1.000).

### 44. The DXA engine moves one line per cycle on its memory port, and one warp's issue loop takes 610 cycles per tile (design; diagnosed, interim; `sm-rate.md`)
- The engine tops out near 52 B/clock for both the copy (part: 103.5) and the decode kernel (the part's tensor bound: 58).
- **Port**: 8 workers share one 64 B line per cycle on the engine's memory port (`VX_dxa_core`, `GMEM_OUT_PORTS = 1`). Instrumented, 3 CTAs x depth 4: requests leave in 81% of active cycles (0.82 line per cycle) with 3.7 workers blocked at the port per cycle; the port still idles 19% of the time because the 8 workers run in step and each waits a memory round trip for its tail. 16 workers fill the port to 0.99 line per cycle (60.4 B/clock against 51.4).
- **Issue loop**: one issuing warp cannot issue faster than one 16 KB transfer per ~610 cycles (48 instructions per tile; the part ~228 cycles). The test kernel also computes two runtime divisions per tile.
- Not explained: with link and memory latency at zero the DXA copy is slower (25.4 B/clock).
- **[2026-11-25] Superseded by items 60, 64 and 67**: two memory ports with row writes (60); "one line per cycle" on a port was a time average, not a stage limit (64); with read overlap and a line per cycle per worker the multi-transfer copy reaches 84-90 B/clock in SimX (67). Still open: one transfer alone 0.38 lines per clock against the part's 1.67.

### 45. `fedp.h` `reduce_f8` shifts by a negative count (undefined behaviour, results unaffected; fix on `perf/fix3`, not merged)
- For fp8/bf8, when exactly one product of a pair is zero and has the larger exponent field, the smaller term is aligned with a shift by a negative count. The shifted value is that zero product, so the result is 0 for any shift; g++ 12 on x86 produces 0 and results are bit-correct, but they rest on undefined behaviour. SimX at `h200s` reaches it on 0.5-10% of fp8 pair reductions.
- Fix 9eecced2b (align to 0 for a negative difference, which is also what the RTL gives) with a unit test built under UBSan (the old header stops at "shift exponent -3 is negative"). Results unchanged over 45M evaluations.
- Checked on the way: at `h200s` the accumulator width never exceeds 32 bits, matching the RTL's 32-bit tree, with no headroom (more than 32 products per evaluation or W >= 30 would pass it).

### 46. SimX: a DRAM read Ramulator holds across reset answers later and wraps the in-flight count (bug, latent; fix on `perf/fix3`, not merged)
- `RamulatorDram::reset()` drops queued transactions and zeroes each channel's in-flight count but cannot reset Ramulator. A read it still held completed later, delivered a response for a request made before the reset, and decremented the count from 0; the uint32 wrapped, and with a nonzero `PLATFORM_MEMORY_QUEUE_SIZE` `can_accept()` stayed false from then on.
- Never reached in 320 runs; shown by a unit test only (`tests/unittest/dram_sim`). Fix 214cff19b: such a read completes inside Ramulator and answers nothing.

### 47. `tests/regression/dogfood`: the sub-test `bar` fails at default arguments, on upstream/master too (bug, test)
- 1,008 result errors with default arguments, on upstream/master as well. CI never runs it that way, so it stayed unseen. Status: found, not fixed.

### 48. The kernel image upload is inside the measured window (measurement caveat)
- Linking two timing kernels into `bwstream`'s and `bwstream_dxa`'s `kernel.vxbin` left `kernel_main`'s code where it was but grew the image the host uploads. The upload is inside the measured window and its extra lines reach memory, so the default runs moved at equal instruction counts: h200s, 22 cores, `bwstream -n256 -u4 -b32` 135,815 -> 138,679 cycles; `bwstream_dxa -e4096 -n16 -d4 -c0` 55,664 -> 54,797 (3b4031f34).
- Fixed on `feature/noc` (the timing kernels build into a second binary; the default `kernel.vxbin` is byte-identical again). The caveat stays for any test: a change in image size alone moves the cycle count.

### 49. Network model, steps 0-1: status (`feature/noc`, head ffb5f9b74, not merged)
- Steps 0-1 (a socket's issue limit on read lines, the DXA engine's memory ports reaching the socket's, SM groups between the sockets and the L2, a launch core mask) are in RTL and SimX on the branch; review findings fixed; the `bwstream` default shift was item 48.
- **Open, lane-shape parity**: with ungated groups the RTL round trip is ~105 cycles against SimX's 87. Hypothesis, not verified: the L2 gets 8 banks instead of 16 with 4-lane groups.
- **[2026-11-25] Superseded by item 65** (steps 0, 1 and 4 merged as 313246121). At the merged head the 15 catalog parity pairs are within 2.0% (`noc-fix.md`); whether this lane-shape round trip was re-measured is not recorded there.

### 50. SimX host-speed stack merged (a2341f5f7, 59 commits; pushed), and the sweep tool that counted empty logs as identical
- **Identity**: cycle-identical to its base 811e78b15 in three build modes: 17 study cases (fresh trees, the profile applied to the whole build), the 310 CI cases as CI runs them, and the 310 with `--perf=1`.
- In the 2026-11-22 host-time comparison, the median speedup was 2.0–7.0× on the measured `h200s` cases and 1.2–1.4× on the default cases. Each row used five alternating before/after pairs on one node, except `gb22`, which had one pair. The last three rows use the default configuration. The 17th cycle comparison, `d_dogfood`, took 233,631 cycles on both revisions. Its `bar` subtest failed on both (item 47), and it has no row in the timing table. [Host timing measurements, section 14](simx-perf.md)

| case | cycles | base wall s | merged wall s | speedup |
|---|---|---|---|---|
| bar1 | 154,182 | 6.5 | 3.2 | 2.03× |
| bw1 | 107,249 | 8.5 | 3.7 | 2.30× |
| bw4 | 109,307 | 45.8 | 19.9 | 2.30× |
| bw11 | 132,106 | 233.4 | 80.1 | 2.91× |
| bw22 | 259,697 | 670.8 | 217.9 | 3.08× |
| dxa4 | 67,926 | 14.6 | 4.1 | 3.60× |
| dxa11 | 38,916 | 20.9 | 5.7 | 3.66× |
| dxa22 | 29,980 | 31.2 | 7.3 | 4.27× |
| gb1 | 665,514 | 43.0 | 16.8 | 2.56× |
| gb22 (one pair) | 1,002,693 | 3,293.1 | 835.9 | 3.94× |
| gtd1 | 974,462 | 224.9 | 44.2 | 5.09× |
| gtm1 | 613,318 | 177.4 | 31.2 | 5.69× |
| roof1 | 132,608 | 21.5 | 3.1 | 6.95× |
| d_sgemm | 792,351 | 2.4 | 1.9 | 1.24× |
| d_sgemm4 | 1,453,274 | 18.2 | 14.5 | 1.26× |
| d_tcu | 83,506 | 0.3 | 0.2 | 1.40× |

- **Corrected timing table**: the table above replaces the earlier ones (`simx-perf.md` sections 5 and 7), which were taken with a default-built runtime stub under an h200s simulator (item 37): identical within that mode, but not the mode the study numbers use.
- **The sweep tool defect** (`perf/sweep/run.sh`, `simx-perf.md` section 11): rows were read with `IFS=$'\t' read`; tab is IFS whitespace, so a row with an empty CONFIGS field collapsed, the command was lost, `bash -c ""` returned 0 with an empty log, and the comparison counted two empty logs as identical. 45 of the 310 cases never ran; the stack was merged on a claim of "310 identical" that was really 265. After the fix and a rerun all 45 are identical; whole sweep: 310 identical, 289 with a cycle count, 301 PASSED (9 OpenCL host cases do not build on this cluster on either side). Rule adopted for every comparison: it must fail when nothing ran.
- **Parked, not to be merged**: `perf/mt3` (multi-thread SimX: 425 of 425 runs cycle-identical, 3.5x at 22 SMs, ThreadSanitizer never ran) and `perf/build2`.

## Added 2026-11-23 (items 51–56 and measurement notes M3–M4)

### 51. With fetch ahead, a warp is fetched past its full instruction buffer, and warps queue behind the slowest load (bug, performance; fix on `feature/fetch-credit`, in verification)
- **Where**: `VX_warp_sched.sv` (credit `ibuf_size_r`, the "all buffers full" pick), `VX_scheduler.sv`, `VX_ibuffer.sv:38`; SimX `core.cpp`. With `VX_CFG_FETCH_INFLIGHT` > 1 "full" is `size >= IBUF_SIZE`, so a core whose buffers are all full stays in the all-full path and keeps picking; `decode_if.ready` is the picked warp's buffer and decode has no stage, so one warp waiting on a load blocks the front end.
- **Evidence** (h200s, one SM, rtlsim, RTL 602af5c84, `bwstream -u4 -b32`): depth 4 against depth 1, n=512 140,758 / 102,205 cycles, n=2048 548,386 / 395,381; fetch and buffer stalls 128% / 171% of cycles at depth 4, 4% / 2% at depth 1. SimX at the same points: 126,128 / 104,270 and 419,474 / 405,204, so the two models also disagree by 10-24% at depth 4.
- **Fix** (approved 2026-11-22; no new knob): with fetch ahead a warp is picked only while its credit is below the buffer size; the all-full path is gone; depth 1 is unchanged. SimX with the fix: n=512 104,279, n=2048 406,539; `fetch_squash` 10,018, `warp_rate` 113,382, `tmem_roof` 62,075, `sgemm` 792,837 unchanged. The RTL runs with the fix are not finished; not merged.
- **RTL confirmed and merged** (5f855c2ae): depth 4 with the fix, rtlsim / SimX: n=512 102,481 / 104,279, n=2048 395,176 / 406,539.
- **Not explained by it**: item 56 (see 58) and the decode kernel (closed by item 60).

### 52. Shared-memory stores take a bank row per clock behind two knobs (design; merged bd7aa26ba, default off; on in `h200s` at 88077548c, local)
- Follows item 43. `VX_CFG_LMEM_WR_MERGE`: store lanes writing different bytes of one 8-byte word share an access. `VX_CFG_LMEM_WR_ROW`: a store engine per LSU block, one row per cycle.
- **Effect** (h200s SimX, 4-byte stores, one CTA): one warp 12.4 -> 5.6 cycles per store; 0.083 -> 0.62 / 0.74 / 0.78 stores per clock at 8 / 16 / 32 warps. The part (M4): 1.000 per clock, one warp 4.06 cycles. rtlsim and SimX within 0.16% on the store kinds.
- **With the knobs on, the other h200s baselines do not move**: `gemm_block` 576,342, `gemm_tmem_decode` 1,320,528, `fetch_squash` 10,018, `warp_rate` 113,382, `tmem_roof` 62,075, `war_order` 342,988. `bar_vis` moves 127,357 -> 148,003 (item 41: not a yardstick).
- **Open, deferred by the user 2026-11-23**: 4-byte loads reach 0.49 per clock against the part's 1.000 (8-byte: 0.98); stores and loads do not share one row per clock as the part does (M4). Designed as `VX_CFG_LMEM_RD_ROW` (`sm-rate.md`), not implemented.

### 53. A plain store through a store engine did not break an LR reservation (bug, found in review of item 52; fixed 27111bf5a, test `lmem_lrsc_store`)
- Separate and open: on unmodified RTL, `lmem_access` fails its LR/SC check in rtlsim with the A extension at 16 warps x 32 threads (expected +512, got +13 / +9). No owner.

### 54. SimX: the ALU block's result switch and two lane-dispatch details now follow the RTL (SimX/RTL divergence, timing; merged be7eb6c39, dd94ad142)
- Follows item 40. The LSU input holds 3 packets when the dispatch has a packet register; a lane-dispatch block without batches is independent of the others; the ALU block's result switch alternates between the integer and the multiply/divide units and the integer unit holds its result.

### 55. `ci/testcase.py` ran parity and cycle-gate cases at XLEN 32 whatever `xlen` the case named (bug, CI; fixed dd94ad142)
- Cases written with `xlen: [64]` were planned at 32 without a message, so the new 64-bit parity cases checked nothing they were written for. The planner now honours an explicit key; cases that name none stay at 32, as upstream validates SimX timing at RV32 only.

### 56. A warp at a barrier beside loading neighbours: SimX is 3-5 times slower than the RTL (SimX/RTL divergence, timing; open, cause not found)
- **Evidence** (h200s, 64 warps, `smprobe -k0 -n2 -i20 -d5000`): rtlsim 50,477 cycles, SimX 89,793 (94,455 with the fix of item 51); the probing warp's median iteration 485 cycles in rtlsim, 2,282 in SimX. Not the front end: the RTL's fetch and buffer stalls are 4% / 0%, and depth 1 gives 500.
- The conditions of `VX_CFG_BAR_DRAIN_SCOPE` 1 read the same in the two models term by term (`VX_wctl_unit.sv:192`, `VX_core.sv:162`, `VX_socket.sv:1029`; `sfu_unit.cpp` `bar_lsu_drained`, `core.cpp` `lsu_stores_landed`), so one of the terms stays busy longer in SimX. In progress: counters per term in SimX, and an RTL run at scope 0 (SimX at scope 0: 294,648 cycles, median 9,580).

### 57. SimX retired a split load on its last issued packet, not its last response (bug, SimX; fixed b653c05dd, by Codex)
- A load that goes out in several packets ended in SimX when the last ISSUED packet came back, though an earlier one could still be outstanding; the warp's pending count dropped and a barrier of the same warp passed 211 cycles early in the reproducer. The RTL ends the instruction on the last outstanding response (`VX_lsu_block.sv`). Fix: one condition in `Core::retire`. New case `parity-bar-vis-split-load`: 15.44% before, 0.28% after.
- It does not explain item 56 (no cycle changes on the six h200s points).

### 58. Item 56 renamed: not the barrier, the memory phases between barriers (SimX/RTL divergence, timing; open)
- With the neighbours' work made equal (Codex, source 602af5c84, h200s): 33,148 cycles in rtlsim, 25,395 in SimX. Median cycles per phase, rtlsim / SimX: global loads then shared-memory stores 6,212 / 3,705; first barrier 832 / 802; shared-memory reads 4,836 / 2,387; second barrier 146 / 194. The barrier brackets agree.
- The gap was still present at the 2026-11-23 revision (`ccd8d3974`): `smprobe -i20 -d5000`, rtlsim / SimX: `-k2 -n2` 39,238 / 45,984, `-k0 -n2` 45,597 / 61,399; the control `-k2 -n1` 37,950 / 40,787 (item 59 is in it). Neighbour loads per cycle 5.4 / 7.4.
- `lmem_rw_order -w64` at h200s shows the same sign and size (16,434 / 18,579 without `LMEM_RD_ROW`, 14,370 / 16,407 with), and agrees within 1.4% without the profile.

### 59. SimX gains less than the RTL from the 64-byte dcache word on two channels (SimX/RTL divergence, timing; open)
- `VX_CFG_DCACHE_CHANNELS` (merged 8f0fcea63): a 64-byte word with two channels per LSU block; with one channel a block whose lanes touch two words needs two rounds (`gemm_block` +18%, `war_order` +23%). On 2026-11-23, Beacon compared one and two channels on an XLEN64 two-core, eight-thread build, holding the 64-byte bank count at one. The second channel added about 7,900 LUTs and 13,900 FFs. The AMO unit used about 15,000 LUTs per bank at 64 bytes and 3,300 at 32 bytes. These area estimates prompted a proposal to narrow the AMO unit.
- h200s `ldstream` lean, rtlsim / SimX: old shape (word 32, no response queue) 252,467 / 245,673; profile shape (word 64, 2 channels, `DCACHE_CRSQ_SIZE` 16) 168,615 / 182,466. The RTL gains 33%, SimX 26%. The small parity case agrees (23,624 / 23,611). Task written: `codex-tasks/dcache-ch2-gap.txt`.
- With the response queue `war_order` closes: 321,222 / 321,423 (329,894 / 343,220 without).

### 60. DXA engine: two memory ports and a bank row per write (design; merged 07a68b311, on in h200s)
- `VX_CFG_DXA_GMEM_PORTS` now honoured by the RTL, `VX_CFG_DXA_LMEM_ROW`, `VX_CFG_DXA_LINE_PER_CYCLE` (off: it made two of three shapes 15-17% slower, unexplained). h200s SimX, B per clock: 51.1 -> 64.8, 53.9 -> 72.1, 49.6 -> 64.9; decode 51.4 -> 58.9; part 105-108. h200s rtlsim 27% faster; the rtlsim/SimX gap on the copy 12.5% -> 7.1%; the decode kernel's gap 13% -> 1.8% (401,699 / 348,388 -> 319,643 / 314,040).
- **Open**: one transfer alone moves 10.5 B per clock (256 lines in 1,145 cycles) against the part's 1.67 lines per clock; a transfer belongs to one worker. Four ports: 50.3 / 82.3 / 58.0 (not adopted). What binds now: the path behind the ports and, with few CTAs, the issuing loop (610 cycles per tile against 290-302).
- **Pre-existing bug found**: the RTL address generator checks out-of-bounds on the outer dimensions only and reads past a row's right edge where SimX writes the fill value.
- **Observation for the study** (not measured on the part): 8 copy CTAs beside 20 plain-load CTAs take 384,963 cycles against 47,426 alone; the loads slow by 0.6%. Same with the knobs off.
- **[2026-11-25] Superseded in part**: `DXA_LINE_PER_CYCLE` is now on in `h200s` together with `LMEM_DMA_RD_OVERLAP`, where it gains on all three shapes (item 67); its loss above was with the knob alone. "What binds now: the path behind the ports" is replaced by item 64's diagnosis (no stage of a port is limited; workers idle and L2 bank stalls).

### 61. h200s now has shared-memory loads through the block engines and the LSU dispatch without gaps (calibration; d353c1c33)
- `LMEM_RD_ROW` 1 and `LANE_DISPATCH_GAPLESS` 3: 4-byte loads and stores 0.98 per clock at 64 warps (part 1.000; 0.68 at 8 warps), one warp 4.88 / 4.80 cycles per load / store (part 4.98-5.05 / 4.06-4.30), a store/load mix no longer starves the loads (10,483 / 26,849 -> 8,438 / 8,437 cycles per iteration). h200s rtlsim / SimX: loads 139,078 / 138,910, stores 139,755 / 139,668, mix 140,238 / 139,944.
- `gemm_block` rtlsim / SimX 555,376 / 519,881 (SimX 6.4% faster; 5.3% at 602af5c84): an open divergence not listed before.

### 62. PLRU replacement evicts while ways are free, never learns from a fill, and with a non-power-of-two way count evicts the way just used (bug, RTL, performance; fixed 1e79f5e6b with SimX, merged 00186b8b3; upstream candidate)
- **Where**: `hw/rtl/cache/VX_cache_repl.sv` (tree PLRU), used by any cache with `*_REPL_POLICY` = PLRU; h200s uses it for the L2 (33 ways).
- **Three defects**: (1) the victim is the tree's way even when other ways of the set are invalid; (2) the tree was written on lookup hits only, so successive fills of a set pick the same way until a hit moves it; (3) the tree spans the way count rounded up to a power of two and the extra leaves were folded onto real ways, but a hit updated only the way's own leaf: after a hit on way 32 then way 17 the tree selects leaf 48, which folds to way 17, the way just used.
- **How it was found**: finding 56/58 (h200s rtlsim slower than SimX whenever warps reuse data through the L2). Same run, 16 warps: 3,024 L2 requests and 1,042 read misses in both models, but 474 dirty L2 writebacks in the RTL against 0 in SimX, which filled invalid ways first and used true LRU.
- **Fix** (RTL and SimX together): lowest invalid way first; leaves without a real way are never chosen; the tree is touched on a fill as well as on a hit. Small cases, rtlsim before -> after (SimX after): 3-way L2 pointer chase 79,713 -> 17,371 (17,389); 33-way stack replay 8,200 -> 5,891 (5,872). h200s rtlsim: stack replay 7,738 -> 5,304 (16 warps), 10,533 -> 8,358 (64 warps), gemm_block 555,376 -> 544,982. Beacon on a 33-way L2: 23 -> 23 levels, L2 bank 21 -> 18, LUT +0.2%. New case `parity-chase-l2-plru`.
- **Not changed**: FIFO replacement also ignores validity (a line invalidated by an AMO passthrough leaves a free way the pointer does not prefer). Default configurations use FIFO and are cycle-identical before and after.
- **Closes** findings 56 and 58: the "barrier" and "shared-memory phase" gaps were this. Left: 64-warp stack replay 5.3%, `smprobe -k0 -n2` 7.3% (time-based neighbours do different work).

### 63. SimX moved every dcache response through a queue in the dMMU that the RTL does not have (bug, SimX; fixed 9d7b5d3fb)
- With VM the dcache's responses pass the dMMU: in the RTL a wire (`VX_mmu.sv`, RSP_OUT_BUF 0), in SimX a 2-entry queue drained one per tick (`sim/simx/mem/mmu.cpp`). The dcache bank's response queue then drained more slowly (57 against 40 cycles) and fills waited about 370 cycles at the bank against 190.
- h200s SimX before -> after (rtlsim): ldstream lean 182,466 -> 173,926 (168,615); bwstream 405,591 -> 394,442 (about 395,000); the old 32-byte dcache shape 245,673 -> 252,912 (252,467). Supersedes the reading in finding 59 that the gap came with the 64-byte word: it was this, made visible by it. New case `parity-dcache-ch2-ldstream-vm`.
- **Open**: at 16 warps x 32 threads WITHOUT VM rtlsim 27,514 / SimX 24,109 (-12.4%); the RTL gets 9% faster with VM, SimX 7% slower (suspect: the dMMU's request-side skid and output pipe).

### 64. DXA rate: where the remaining gap to the part is (diagnosis and design study; no code merged; `dxa-port.md`, `tma-rate.md`)
- No stage of a DXA memory port is limited to a line per two cycles; "0.56 line per clock per port" was a time average. Of the port's cycles 28% have no worker with a line to issue (a transfer is bound to one worker; a one-warp CTA takes about 420 cycles between transfers), and 22% of the offered cycles are blocked by the L2 bank stalling on its 2-slot response queue.
- Options measured in SimX (B per clock on three shapes; part 105-108; single transfer in lines per clock, part 1.67): baseline 66.1 / 73.2 / 73.8, 0.38; a transfer split over 2 workers 70.0 / 80.2 / 73.6, 0.73; over 4 workers 67.9 / 66.8 / 38.8, 1.21; ordinary loads of another row during a DMA write ("read overlap") 72.8 / 81.8 / 80.2; read overlap + a line per cycle per worker 83.8 / 89.8 / 87.6; everything together 94.3 / 96.4 / 75.7, 0.73. No combination meets both targets.
- The model stops every load pass while the DXA writes shared memory; the part barely slows loads (0.9998 -> 0.977 per clock). That is the largest single effect and the one being implemented (`feature/lmem-dma-rd`, in progress).
- L2 replacement (finding 62) does not matter for the streaming copy (584 evictions in a run).
- **[2026-11-25] Superseded**: the read overlap is merged (c4362ef63) and on in `h200s` with `DXA_LINE_PER_CYCLE` (553ec0818): item 67.

### 65. Network model: review findings fixed on `feature/noc2` (e1ce1e145, 38 commits on 8a56e7483; not merged)
- Independent review (`noc-review-codex.md`): two F3 (standalone SimX could finish before dispatching a CTA; a valid default lane count aborted the SimX switch), six F2, two F1. Nine of ten fixed with a test each (`noc-fix.md`); open: logic depth and area.
- Knobs off: h200s at 22 SMs identical in instructions and cycles on eight kernels. Knobs on: 14 of 17 SimX/rtlsim pairs within 2%; the three above 3% come from the two-DXA-port configuration with every NoC knob off (16,752 / 15,598, +7.4%), an open gap of the DXA engine, not of the NoC. The author's "+4.0% / -2.6%" had no rows behind them.
- Next: rebase onto 00186b8b3 (`feature/noc3`), then merge.
- **[2026-11-25] Status: merged.** `feature/noc3` (ecaa43a00, the 38 commits rebased onto 00186b8b3) merged as 313246121: steps 0, 1 and 4 (SM groups between the sockets and the L2, rate gates on a socket's read lines and on a group's returns, a launch core mask), every knob default off. Check on the rebased branch (`noc-fix.md`, "NoC3 rebase"): knobs off, `h200s` at 22 SMs identical in instructions and cycles on eight kernels and on 51 of 51 touched catalog legs; knobs on, the 15 catalog parity pairs pass, largest gap 2.0%; the replay rows at 3% or more are DXA rows (`P_dxp2` +7.4% with every NoC knob off, `P_dxgrp` +4.5%, `j_dxap` -4.0%). Two-core Beacon: 26 levels with the knobs off and on; on, +0.74% LUT and +3.98% FF; the NoC switch is 15 levels, the request-side gates 9. One-SM `h200s` SimX at the merged head equals the values before it (`open-threads.md`, 2026-11-24 16:15). Open: synthesis timing and area, XRT integration. Step 2 is item 68. The fork subsequently removed the fitted gates and delays. Item 71 records the removal, the separate step 3 experiment and the 2026-12-03 change to the width of each `h200g2` group uplink (32 to 16 lanes).

## Added 2026-11-25 (items 66-71; status of 65; dated "superseded" lines on 39, 43, 44, 49, 60, 64, M2)
Sources: `open-threads.md` (updates 2026-11-24 16:15 to 20:50), `tma-rate.md` (Stage 2a and the parity follow-up, 2026-11-24 14:45 to 23:32), `noc-step2.md` (all sections), `noc-fix.md` ("NoC3 rebase"), `dxa-port.md`, `tpc-placement-and-borrowing.md` C.1, `profiles/h200s.json` and `profiles/h200g2.json`, and the commit messages quoted by hash. Work branch local head 553ec0818 before this round's two commits; nothing pushed in this round. The status of 65 is in its own entry above.

### 66. SimX let a shared DXA memory port pass a later response to another worker while the addressed worker could not take its line (SimX/RTL divergence, timing; fixed 7966e9661, merged 7c0813e3d)
- **Where**: `sim/simx/dxa/dxa_core.cpp`, `dxa_core.h`. The RTL holds a GMEM port's response until the selected worker's capture register accepts it. SimX moved the response into a queue at the worker and advanced the shared port while that worker waited, so the next response, for another worker, went first.
- **How it was found**: the `h200s` enable of items 67 and 60 (`LMEM_DMA_RD_OVERLAP` + `DXA_LINE_PER_CYCLE`) left rtlsim 13.4% slower than SimX on the DXA copy at full size, against 2.3% before the knobs (`open-threads.md` 20:50). Traces of a reduced copy (`tma-rate.md` 21:33): in the RTL all 28,672 accepted responses are captured on the cycle they are accepted, and port 0 holds one tag at clocks 3612-3613 while worker 0 cannot take it; in SimX worker 2's response enters at 3669 and is captured at 3674, while worker 0's, entering at 3670, is captured at 3671. An accepted SimX response took up to 18 clocks to reach its worker.
- **Fix**: SimX keeps each response at its port head until the addressed worker captures it; the request side keeps its arbitration and delay. New CI case `dxa:model_parity-bwstream-dxa-shared-response` (RV64, eight warps, default 5% threshold).
- **Evidence**: reduced eight-warp copy (HBM3E, 16 workers, both knobs on, 9,345 instructions on each model): SimX 40,548 -> 45,317 cycles, rtlsim 43,659; CI gap 7.13% -> 3.80%. After the fix every SimX port presents the same tag through each stall and every response is captured on its acceptance cycle; longest hold 6 cycles in SimX, 5 in the RTL. One-SM `h200s` with overlap and LPC on, rtlsim / SimX before -> after (`tma-rate.md` 23:32): `bwstream_dxa -e4096 -n32 -d2 -c0` 48,702 / 42,938 -> 45,248 (RTL excess over SimX 13.42% -> 7.63%; 7.09% with the CI's RTL denominator); `gemm_block -m16 -n1024 -k4096 -s1` 472,826 / 439,399 -> 443,681 (7.61% -> 6.57%; CI 6.16%); `smem_rate -k22` 140,238 / 139,931, unchanged (0.22%). With both knobs off the fix moves SimX too: copy 54,072 -> 55,624, `gemm_block` 513,734 -> 521,456.
- **Open, cause not found**: the copy (7.09%) and `gemm_block` (6.16%) are still above 5%; the reduced overlap-only control is 12.30% after the fix. One CTA agrees (14,078 / 14,059 cycles, 0.13%). Seven CTAs differ by 3,761 cycles with 16 tiles (12.69%) and 3,454 with 32 (7.09%), and the extra 112 transfers take 19,069 / 19,376 cycles: the gap behaves like an offset that forms early, not like a slower line rate (inference). The earliest observed difference is before the DXA queue: in a traced reduced copy the RTL admits warp 5 first and SimX warp 3, and the RTL takes two cycles from admission to worker allocation where SimX takes one (adding that stage to SimX moves the full copy by 131 cycles only). Probes that changed little: shared replay in the unit MMU (+26 / -25 cycles), registered-ready worker inputs (none), bypassing a SimX unit-MMU response stage (copy +630, `gemm_block` -2,043, with a latency change). In `gemm_block` nearly all of the gap is inside the K walk (468,209 / 437,756). A separate ordering difference in the socket's unit MMU (the RTL keeps a filled entry live and elects one replay head over its clients; SimX retires the entry on fill and uses per-port queues) is shown by a standalone SimX witness and is not fixed.
- One factor at a time on the reduced copy before the fix (RTL - SimX over RTL): baseline +7.13%, 8 workers +2.30%, 4 workers +0.92%, VM +10.18%, 256 in-flight slots -4.71%, L2 link latency 0 -121.73%. The gap grows with pressure on the two shared ports and its sign depends on the geometry.

### 67. Shared-memory loads to rows the DXA is not writing proceed while it writes (design; `VX_CFG_LMEM_DMA_RD_OVERLAP`, 36f0e32ab merged c4362ef63, default off; on in `h200s` together with `DXA_LINE_PER_CYCLE` at 553ec0818)
- **Rule**: in a cycle when the DXA writes shared memory, an ordinary LSU load pass may use the banks' read port if every bank row it selects differs from the rows of the byte-enabled halves of the staged and the incoming DMA beat (the two halves may carry different rows). A load to a row being written waits. TCU row reads keep priority on the read port; LSU stores and atomics still share the write port with the DXA; the last DMA beat completes after its SRAM write. Both models refuse the knob in a build without a DXA. RTL `hw/rtl/mem/VX_lmem_unit.sv`, `VX_lmem_engine.sv`, `hw/rtl/core/VX_mem_unit.sv`; SimX `core.cpp` and the local memory.
- **The part's measurement behind it** (M4, `results_gpu/h200_smr_summary.txt`): a TMA stream moves the H200's shared-memory loads from 0.9998 to 0.977 warp-loads per clock, so loads and TMA writes together exceed one 128 B row per clock (0.977 x 128 + 76.08 ≈ 201 B), while TMA writes and stores share. Before the knob the model stopped every load pass while a DMA beat was at the banks (`VX_lmem_unit.sv` `pass_en = ~dma_valid`, `dxa-port.md`). That the part does it with a separate read port is an inference, not a measurement.
- **SimX** (one SM, `h200s`, base 00186b8b3, `tma-rate.md` 15:09): `bwstream_dxa -d2` / `-d4` (16 KiB) 73.34 / 66.08 B/clock -> 81.60 / 71.62 with overlap -> 90.03 / 84.40 with overlap and LPC; 8 KiB `-d4` 74.28 -> 81.02 -> 88.24; `gemm_block` 513,734 -> 442,182 -> 439,399 cycles; decode multiply 58.94 -> 58.92 B/clock; the other ten points unchanged to the cycle. With the knob off all 16 points equal the base.
- **rtlsim**: the four small parity cases with overlap on are within 0.263% (`lmem_dma_rd` 17,759 / 17,774; `dxa_rowmix` 1,559,339 / 1,558,640; `dxa_corun` 55,452 / 55,473; `lmem_rw_order` 1,516 / 1,520). Reduced HBM3E RTL (64 warps), LPC off -> on with overlap on: 32 tiles 78.11 -> 84.06 B/clock, 256 tiles 84.35 -> 90.47 (SimX 85.84 -> 90.51, 89.37 -> 94.90). At `h200s` size the pair opened the 13.4% gap of item 66. Reduced 32-tile copy before item 66's fix, gap by setting: neither knob 1.73%, LPC only 4.69%, overlap only 9.01%, both 7.13%.
- **2026-11-25 comparison.** One-SM `h200s` SimX, both knobs on at `553ec0818` (`hn_*`) and both off at `7c0813e3d` (`h7_*`). Both revisions include item 66’s fix. Results in on / off order: `bwstream_dxa -d2` 337,648 / 436,070 cycles (86.95 / 67.33 B/clock), `-d4` 157,887 / 194,587 (79.70 / 64.66), `-n32 -d2` 45,248 / 55,624, `gemm_block` 443,681 / 521,456, `gemm_tmem_decode` 1,150,323 / 1,152,917. The other eleven points are equal in both: `fetch_squash` 10,017, `warp_rate` 113,380, `tmem_roof` 61,878, `bwstream` 394,065, `war_order` 320,317, `ldstream` lean 173,098, `ldstream` 314,406, `smem_rate` `-k14` / `-k13` / `-k22` 139,069 / 139,576 / 139,931, `lmem_access` 7,713,082. Item 66's fix took the knobs-on copy from 90.03 / 84.40 to 86.95 / 79.70 B/clock.
- **Beacon** (two-core custom configuration): maximum 26 levels and the mean of the 50 deepest paths (24.6) unchanged; the path from the DXA arbiter through row admission 11 -> 14 levels; LUT +0.112%, FF +0.377%; BRAM, LUTRAM and DSP unchanged. Not measured: placed-and-routed timing.
- **Against the part**: with both knobs the three multi-transfer shapes reach 84.40 / 90.03 / 88.24 B/clock in SimX (before item 66's fix), below the 96.3 acceptance (90% of 107); one transfer alone is 0.377 lines per clock with LPC against 1.67. The next design step proposed in `tma-rate.md` (one transfer's lines scheduled over both line paths, 16 live transfers kept) is not started.

### 68. An L2 slice bound to one memory channel, and the two-group shape `h200g2` (NoC step 2; `VX_CFG_L2_SLICE_BIND`, default off; 1b82fc175, dff377467, merged 1543ad364)
- **Address function** (`sim/common/addr_map.h`, used by the cache and both memory-model adapters): for a power-of-two slice count, with G = log2(granule) and S = log2(slices), the slice number is bit G and bits G+2..G+S, with the higher address bits XOR-folded into them; the channel-local address drops those S bits, moves bit G+1 down to bit G and keeps the lower bits. At 32 slices and a 256 B granule PA bits 8, 10, 11, 12 and 13 select the slice and PA9 stays local. The inverse restores the dropped bits. One slice is the identity. The part's slice bits 8, 10 and 11 at 256 B are inferred from address experiments with low confidence; bits 12-13 and the fold are modelling choices (`h200g2` sources).
- The cache and the external bus carry physical addresses; native rtlsim sends channel-local addresses and its harness inverts them before backing RAM; SimX keeps physical addresses to backing RAM and gives the DRAM timing model the channel-local one.
- **Identity and parity**: knob off, 26 of 26 checks equal 313246121 in instructions and cycles (eight `h200s` apps at 1 and 22 SMs, five cache cases on each model; `results/noc_step2_dff377467/identity-disabled.tsv`). Knob on, XLEN64 parity: sector merge 0.22%, finite DRAM queue 1.44%, lazy fill 2.25%, cold VM chase 0.25%. A one-slot DRAM probe found both DRAM backends stopping admission after the third read; fixed before the merge. An independent review (GPT-6.2 Astra) cleared its F2 and F3 findings at the final head. Two-channel Beacon: maximum and top-50 depth unchanged (26, 23.3), but the pin-matched L2 egress path grew from 6 to 14 levels on 4 bits, because the removed omega stages had registered part of the route (open).
- **`h200g2`** (`profiles/h200g2.json`): 32 SMs in two groups of 16, 32 slice-channel pairs over two HBM3E stacks (1.6 TB/s nominal; study roof 1,544 GB/s = 96.5%), one L2 shared by both groups (640 KiB per SM against about 465 KiB on the part), no partitions and no fabric. The 2026-11-25 sweeps below used 32 uplink lanes per group, a 648 B/clock group return gate and a 113 B/clock SM ingress gate. The fork removed both gates on 2026-11-26 and selected 16 lanes per group on 2026-12-03 (item 71).
- **First sweep, an instruction-bound kernel** (`bwstream -n2048 -u4 -b32`, `noc-step2.md` "Final h200g2 bandwidth"): 1 SM 97.7 GB/s, 16 SMs 1,350, peak 1,459 at 20, 1,420 at 32 (92.0% of 1,544; 872 before the channel-local path). It first reached 98% of its peak at 20 of 32 SMs. That count was an artefact of the kernel: one SM runs it at about 49 B per clock, bound by its own instruction stream, so the count says nothing about the network.
- **Second sweep, memory-bound kernels** (`noc-step2.md` "lean load and TMA resweep"): `ldstream` lean 197.2 GB/s at 1 SM (99.6 B per clock), peak 1,315.6 at 10 SMs, 98% of that peak first at 8 of 32 SMs (25%), 1,234.9 at 32; `bwstream_dxa` 161.1 at 1 SM, peak 1,359.7 at 16, 98% first at 16 of 32 (no point sampled between 8 and 16), 1,273.4 at 32. The design expected about 11 SMs (23% of the scaled shape; the part's figure is 17%). The peaks themselves are 85.2% and 88.1% of 1,544 (item 69).
- **Packed against spread** (cores 0..N-1 against 0, 16, 1, 17, ...): lean 8 SMs 1,087 / 1,302 GB/s (spread +19.8%), 16 SMs 1,109 / 1,300 (+17.2%); TMA 8 SMs 1,142 / 1,170 (+2.5%), 16 SMs 1,212 / 1,360 (+12.2%). With the group gate removed the packed lean point recovers 84.5% of the difference at 8 SMs and 59.8% at 16. The design predicted a ratio of about 1.21 at 16 SMs. On the part, 8 SMs in one GPC get 1,274-1,277 GB/s (the GPC limit) against 1,611-1,893 spread (`tpc-placement-and-borrowing.md` C.1); the model's packed 8-SM lean point (1,087) is 15% below that GPC limit. The part's spread points are below its memory roof and the model's are at it, so the spread columns cannot be compared.
- **Open**: the 48-channel (non-power-of-two) remap of design §4.5; the deeper local L2 egress paths; the profile check puts L1 latency (30.1 against 35 cycles) and `h200s` L2 latency (241.4 against 273) outside its 10% (`h200g2` L2 262.6 against 290 and DRAM 512.3 against 546 are inside).

### 69. The multi-SM bandwidth ceiling: 85-88% of the target and a 6% roll-off from the peak to 32 SMs (calibration limit; left as a known limit by the user's decision of 2026-11-25)
- **Measured** (`h200g2` SimX at cece299d3, `noc-step2.md` "h200g2 bandwidth ceiling"): lean peak 1,315.6 GB/s at 10 SMs (85.2% of 1,544), 1,234.9 at 32 (-6.1% from the peak); TMA peak 1,359.7 at 16 (88.1%), 1,273.4 at 32 (-6.3%). The part holds its plateau: spread TMA 4,557 GB/s at 32 SMs, 4,632 at 64, 4,631 at 132; plain loads 4,428 / 4,555 / 4,553 (`results_gpu/h200_tpc_network.txt`).
- **What was tried** (130 full-device runs, all passing the functional and placement checks; the 16 baseline points reproduce the earlier sweep exactly): L2 MSHR 512 and 1,024 per slice (best 1,341.0 at 16 SMs = 86.9%; 1,301.9 at 32, still -2.9% from 16); a Ramulator front-end admission limit of 64 / 128 / 256 (lower plateau or no change); scheduler window 128 / 512 / 1,024 (no gain; 1,024 raises read latency to 1,010 DRAM clocks); the SimX L2 memory-request and memory-response handoffs and the L2 CRSQ (changes of 10 GB/s or less); group return gate off (+2.2 GB/s at 32 SMs); SM ingress gate off (-6.2); 36 bank-bit permutations on a DRAM-only driver, two of them on the full path (one raises 32-SM TMA to 1,411.2 = 91.4% but drops 16-SM TMA to 1,150.7; both rejected); column-first and parallel row/column command scheduling (lean 32 SMs 1,258.2, roll-off still 6.2%); CTA start staggers (1,246.3-1,254.9).
- **What it is not**: not the network (the gates off move the 32-SM rate by 0.5% or less); not uneven channels (read counts within 0.8-3.3%); not the DRAM model's ceiling on a favourable stream (one channel driven alone: 50.0 GB/s on open-row hits, 48.8 with requests interleaved per 64 B, 45.7 per 1 KiB row visit; times 32 that is 1,463-1,560 GB/s).
- **What it is** (inferred from counters and replays): the order in which requests arrive at each DRAM controller, plus finite L2 miss tracking. With more SMs, more CTAs visit different rows of the same banks: read row conflicts 2.78% at 1 SM, 10.94% at the 10-SM peak, 26.56% at 32, and 92.7-94.8% of the sampled conflicts follow another CTA's row in that bank. Channel 0's recorded input replayed in order at one channel: the 32-SM order with its writes gives 37.9 GB/s, the reads alone 47.6. Those writes are thread-stack stores at kernel start (12.6% of the 32-SM sample, 1.7% of the run; `ldstream` has a 304-byte frame), but TMA has almost no writes (8,412 for 14.7 M reads) and still rolls off 6.3%. L2 MSHR stalls go from 41.1 to 76.4 per 1,000 reads between the lean peak and 32 SMs.
- **Decision**: the user decided on 2026-11-25 to leave this as a known limit. The profile keeps the 256-entry MSHR and the 256-burst window; the measurements give no MSHR size, controller policy or bank-bit assignment of the part.
- **Scope of the result.** The 85–88% peak and roughly 6% roll-off describe the 2026-11-25 profile with 32 uplink lanes per group. The measured H200 sustained its plateau. Item 71 records the changes on 2026-11-26 and 2026-12-03.

### 70. Corrections to earlier descriptions of the `h200s` SM (descriptions; found while drawing the SM, 2026-11-24; no code change)
- `h200s` is a TMEM build (`TCU_TMEM_ENABLE`): `tc.mma` runs on the TMEM MMA engine and the accumulator lives in tensor memory; the warp-level WMMA path uses 8 of the 16 FP16 products. wgmma is not available in a TMEM build (`h200s` sources). A description of the `h200s` tensor path as warp WMMA or wgmma is wrong.
- The dMMU sits before the dcache: translation is on the path from the LSU into the dcache, and the dcache works on physical addresses (`hw/rtl/VX_socket.sv`, the `VX_mmu` instances; the iMMU likewise before the icache).
- A dcache bank i sends its misses to memory port i.
- Port 0 of the socket also serves the texture cache (`open-threads.md` 19:30).
- TCU latency is 5 in the synthesis flows (Vivado, Quartus, ASIC) and 4 in simulation (`VX_config.toml`, `tcu_latency_tfr`): rtlsim and SimX time a tensor unit one cycle shorter than the one that would be synthesised.
- LMEM is 228 KiB (233,472 B) in a 256 KiB address window (`LMEM_LOG_SIZE` 18, inherited from `profiles/h100.json`).
- Earlier notes and figures that say otherwise are wrong on these points; they are not rewritten.

### 71. Fitted NoC bandwidth limits and delays removed

The 2026-11-25 `h200g2` experiments used token buckets to fit two measured H200 limits, 110–116 B/clock into one SM and about 1.28 TB/s out of one GPC. The group gate accounted for most of the eight-SM packed/spread difference in item 68. Turning the group or SM gate off separately moved the 32-SM rate by +2.2 or −6.2 GB/s in item 69.

On 2026-11-26 the fork removed `SM_INGRESS_BYTES`, `NOC_UPLINK_BYTES`, `NOC_UPLINK_GATE_REQ`, `NOC_SM_LATENCY` and `NOC_UPLINK_LATENCY` (`b43197604`). These gates and constant delays imposed measured values without modelling the hardware that produced them. The two 16-SM groups in `h200g2` still share one L2. On 2026-11-25 the step 2c prototype (`feature/noc-step2c`, `93f9c0377`) added the four-group `h200g4` profile with one shared L2. Step 3 (`feature/noc-step3`, `39c4ea77b`) built on it and implemented two L2 partitions with links between them. Both experiments remained outside the 2026-12-03 fork tree.

On 2026-12-03 a profile-only change (`48a009afb`) set `VX_CFG_NOC_UPLINK_PORTS` to 16 lanes per group, down from 32. Each lane carries one 64-byte line per clock, giving each group a structural width of 1,024 B/clock. The fork chose this width. The H200’s physical lane count is unknown. [Current h200g2 profile](../../profiles/h200g2.json)

## Merged since 2026-11-26

### 72. SimX L2 response stages hold their own entries

SimX reserved one of the consumer’s two response slots for the entire switch traversal. Even a consumer ready every cycle could have only two responses in flight. On 2026-11-26 the fix (`c4227d068`, merged in `401fd1d14`) gave each registered switch level its own storage and backpressure on the path with read merging and slice binding both disabled. The parity cases exercise a 16-bank L2 with link latencies of 0 and 94 cycles. [L2 response parity cases](../../ci/testcases/core.yaml)

### 73. Shared TLB page walks take turns

Reusing low-numbered MSHRs could leave an older page walk waiting indefinitely. On 2026-11-27 both models began advancing round-robin priority when the walker issue buffer accepts a request (`06182cf40`). With four slots, all four initial misses received a grant within four grants. In a separate 4 KiB-page sweep, 13 of 31 workloads completed under the original watchdog, up from zero. [RTL test](../../hw/unittest/tlb_walk/main.cpp) · [SimX test](../../tests/unittest/tlb_walk_fair/main.cpp)

### 74. A SimX barrier waits through the MMU and LSU’s last handshake

SimX could report a drained MMU or LSU on the same edge that consumed its final output or pending read. The RTL still sees the entry on that edge. The 2026-11-27 fix (`b435c59bc`) preserves that busy cycle. In the one-SM `h200s` post-MMA `gemm_block` measurement, SimX went from 451,686 to 471,872 cycles against 472,826 in RTL. [MMU parity case](../../ci/testcases/vm.yaml) · [LSU parity case](../../ci/testcases/core.yaml)

### 75. L2 refetches and fills share the bank under sustained memory responses

A queued refetch for a fill without data could run only in a cycle when the bank’s memory-response input had no valid response (`mem_rsp_valid=0`). A continuous stream could starve it. On 2026-11-27 the bank in both models began alternating between competing streams on accepted work (`2094c8207`). The directed refetch ran after the first of 12 memory fills, previously after all 12. The same merge made SimX arbitrate cached and bypass responses as the RTL does. On `h200s`, `bwstream_dxa -e4096 -n32 -d2 -c0` fell from 48,702 to 42,512 cycles on rtlsim. In the same suite SimX took 46,870 cycles before and after the bank fairness change. [Directed cache cases](../../ci/testcases/unittest.yaml)

### 76. SimX reserves cache queue space at the RTL handshakes

The 2026-11-27 fix (`ec086a4c5`) derives each request FIFO’s depth from the RTL, reserves space for requests already in the pipeline, and frees return slots on downstream acceptance. The forwarded fill stays at the head until the response queue takes it (items 10 and 23). With the memory port stalled, both models accepted 18 or 34 requests for 16- or 32-entry FIFOs. The same `h200s` DXA copy measured 44,525 → 40,052 cycles in SimX against 42,512 in RTL. [Cache queue tests](../../tests/unittest/cache_queues)

### 77. Both simulators connect DRAM through one backpressured adapter

Native rtlsim previously accepted completed reads into an unbounded host queue and released controller credit before the device accepted the response. The shared adapter merged on 2026-12-03 (`c526b6228`) holds one tagged response per physical port. A later completion for that port retries while the device is stalled. On the same `h200s` copy, rtlsim measured 42,512 → 42,811 cycles and SimX 40,052 → 40,609. The separate eight-warp DXA parity case still exceeded its 5% limit at 8.11%. [Shared adapter](../../sim/common/dram_memory_adapter.h) · [Adapter tests](../../tests/unittest/mem_adapter)

## Plain-load calibration (not adopted)
Sources: `notes/ld_calib.patch` (load-calibration copy `src_ld`, SimX only, with path counters behind `PATH_STATS`), runs `results/ld_*` and `results/wrr_ld*`.
- **The L1 input limit.** A warp's 64 B coalesced line is two 32 B dcache requests to one bank: the dcache's read merge takes reads of the same word only. One SM streaming plain loads plateaus at **~139 GB/s per SM** (`ldstream` lean, one SM: L2-resident `ld_fa_ll_a32` / `_a64` 140.7 / 138.8; DRAM `wrr_ldl64_def` 139.0, `_k2f` 139.7, `_k4f` 138.4). The real H200's per-SM ingress is 215-230 GB/s (item 21, `h200-l2-structure.md`).
- **Candidate `VX_CFG_DCACHE_READ_MERGE_LINE`** (`ld_calib.patch`: the merge takes any reads of the same line, each port keeping its own tag and word, so the two 32 B words are one bank access; the RTL cache has this as `READ_MERGE_LINE`, which the icache uses). Reported at **183-185 GB/s** per SM; the run behind that figure is not among `results/ld_*`. In the runs that are there (`ld_msf_*` against `ld_mst_*`; the `msf` runs also set the patch's barrier scope 2, so they are not the merge alone): `ldstream` lean, 1 SM 130.2 -> 153.5 GB/s, 4 SMs 122.1 -> 144.0, 11 and 22 SMs unchanged (memory-bound); `gemm_block -s0` on 1 SM 768,809 -> 662,501 cycles; `gemm_tmem_decode` with load staging on 1 SM 1,815,684 -> 1,645,449.
- **Status**: kept as a candidate, not in `h200s`, until the per-warp rate work (item 22) lands.

## Measurement notes (real GPU; not Vortex items)

### M1. cuBLAS 13.4 returns NaN or wrong values for BF16 GEMMs under an MPS active-thread percentage
- Source: `h200-go-nogo.md` §0 and §3 (raw `results_gpu/h200_gng_c_diag.txt`, `h200_gng_c_gemm.txt`, `h200_gng_c_qwen_mask.txt`). PyTorch 2.15.0+cu132 with cuBLAS 13.4.1, driver 615.71.09.
- Qwen3.5-9B alone in an MPS client: wrong output (`!!!!`, the argmax of all-NaN logits) at 80/70/40/20% (104/92/52/26 SMs read back), correct at none/100/60/10% (132/132/78/12). First failing module `layers.0.mlp.gate_proj`, a plain BF16 `nn.Linear` with finite inputs. Standalone `F.linear` on Qwen's shapes: bad on 18 of 30 shapes at 80%, 7 at 60%, 25 at 40%, 0 at 100%. Not the script, uninitialised memory, Triton/FLA or the co-runner.
- With the SM allotment set by a TPC mask instead, the output is correct at every SM count (26-132).
- The 2026-11-21 correction excludes Qwen at 80/70/40/20% and co-runs with the LLM at 20/40% because their outputs contained NaNs. The study did not verify DiT output at reduced MPS percentages. The Qwen runs with TPC masks produced correct outputs, but host-bound decode slowed by 2.5× and CUPTI stalled, leaving kernel times under the mask unmeasured. [Measurement exclusions](corun-workloads.md)

### M2. The tensor-core roof per actual SM clock is 4,096 FLOPs, not 3,786
- Source: `h200-wgmma-width.md` (2026-11-22; FP16 in, FP32 accumulate, m64nNk16, one CTA on one SM, medians of 5 trials, every cell passed the exact check).
- One warpgroup reaches 4,096 FLOPs per clock with operands from shared memory at N >= 64 (N = 8 / 16 / 32: 910 / 1,638 / 2,731, bound by 128 B per clock of operand reads); more warpgroups or CTAs never add throughput.
- The clock is the actual SM clock: 1.800 GHz on tensor-active SMs while NVML reports 1980 MHz. "3,786 per clock" (989.5 TFLOPS / 132 / 1.98 GHz) is therefore the wrong normalisation.
- The initial comparisons in items 14, 17 and 19 used the reported clock. On 2026-11-25 the `h200s` profile description adopted 4,096 per measured SM clock. The model’s 3,684 FLOPs/clock/SM is 90% of that figure.

### M3. Branches per clock on a full SM depend on the code size, and a second CTA on an SM barely runs (`results_gpu/h200_brcap_summary.txt`)
- 32 warps: 1.58 branches per clock with 1.6 KB of code, 1.08 with 12.4 KB, 0.93 with 24.7 KB.
- Two CTAs of 32 warps on one SM: the older takes about 99.7% of the issue slots, so earlier "64-warp" figures of the part are 32-warp figures.

### M4. Shared memory moves one bank row per clock, shared between stores and loads (`results_gpu/h200_smr_summary.txt`)
- One CTA, 4-byte accesses: stores 1.000 per clock at 8 / 16 / 32 warps (one warp: 4.06 cycles per store); loads 1.000 (5.05). At 8 and 16 bytes the bytes per clock stay 128.
- Stores and loads together sum to 1.000 per clock: interleaved 0.400 + 0.600, halves 0.563 + 0.437, 8 + 24 warps 0.200 + 0.800, 24 + 8 warps 0.667 + 0.333.
- TMA: no engine plateau up to 16 outstanding transfers, ceiling 105-108 B per clock; one transfer 1.67 lines per clock after about 340 cycles; issue cost 104 cycles bare, 290-302 in the full loop. TMA writes hardly slow loads (0.9998 -> 0.977) but share with stores (stores 0.636; TMA 80.8 -> 37.7 B per clock).
- L1-resident loads: 128 B per clock at any width.

## How these were found (for the talk)
- We used H200 measurements to test hypotheses about bottlenecks. When cycles or bandwidth differed, we compared traces, changed one structural feature at a time and recorded the remaining difference.
- Wrong turns worth showing: bank count as the stream limit (artifact); "DXA is cluster-shared" (stale comment and design doc; one engine per SM since 2026-07-11, `7d6950de5`); buffer overwrite as the M=256 cause (it was the dcache); the first dcache fix (opened a new hole, caught by review).
- Tools that paid off: rtlsim parity runs from frozen copies; the LSU shadow checker (`notes/m16_memchk_debug.patch`); a directed test per bug; independent review before pushing.
- The 2026-11-21 H200 correction distinguishes weight size from DRAM traffic. Nsight Compute counted 178–209 GB across 2,615 kernels in one Z-Image-Turbo DiT forward with 12.3 GB of weights. Over the 153.6 ms solo forward that is 1.16–1.36 TB/s, or 25–29% of the measured 4.63 TB/s roof. The earlier 1.7% counted only weights. [DiT counter measurements, section 3](h200-go-nogo.md)
- Qwen3.5-9B decode reached 3.1–3.2 TB/s (65–68% of nominal bandwidth) when averaged over its matmul kernel time. The full decode step included host time. M1 records why the claim of 72% throughput at 20% MPS was withdrawn and why the DiT scaling sweep at reduced MPS shares remains unverified. [Workload measurements](corun-workloads.md)
