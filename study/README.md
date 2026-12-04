# Vortex and H200 measurements

The goal is for pending work to make progress under contention in RTL and
SimX. H200 measurements show where the model is faster or slower. The model
status page gives the measured gaps by workload and identifies missing
comparisons. [English](notes/h200-model-status.md) · [한국어](notes/h200-model-status.ko.md)

| Path | What |
|---|---|
| `notes/upstream-pr-candidates.md` | Every finding (bugs, calibration, tests) with evidence and status |
| `notes/upstream-pr-candidates.ko.md` | The same in Korean, brought up to the current state |
| `notes/h200-model-status.md`, `notes/h200-model-status.ko.md` | Reproduction settings, one-SM SimX and rtlsim cycle counts, multi-SM off-chip bandwidth, and comparisons with measured hardware (English and Korean) |
| `notes/upstream-issue-drafts.md` | Three SimX/runtime issue drafts against upstream as of 2026-11-20 |
| `notes/open-threads.md` | Dated investigation log, 2026-11-20 through 2026-11-25 |
| `notes/corun-workloads.md` | The co-run scenario (Qwen3.5-9B decode beside Z-Image-Turbo) and its real-H200 measurements |
| `notes/vortex-design-inefficiencies.md` | Core and DXA findings |
| `notes/tpc-placement-and-borrowing.md` | Real H200: does borrowing other SMs' TMA help, and what placement over TPCs and GPCs does to a memory-bound job |
| `notes/h200-l2-structure.md` | Real H200: L2 partitions and hash, latencies, the per-GPC and cross-partition limits, the bystander effect, the per-SM ingress |
| `notes/h200-go-nogo.md` | Real H200: go/no-go experiments A, B, C: a lane-sized kernel never co-resides with a tensor-core GEMM (A), the bypass test is undecided (B), cuBLAS 13.4 computes NaN under MPS percentages and the DiT's real DRAM traffic (C) |
| `notes/h200-bystander.md` | Real H200: why a saturated GPC slows SMs elsewhere (a backlog of unique-line requests at the L2 slices serving it), a model, and the in-flight cap that avoids it |
| `notes/gpu-noc-sources.md` | What the primary sources (NVIDIA documents, patents, papers, Accel-Sim) say about the SM-to-memory network, with quotes |
| `notes/related-work-placement.md` | Related work on GPC/partition placement, per-SM bandwidth and SM sharing, against our measurements |
| `notes/noc-and-design-space.md` | SM-to-memory paths at `3ae4586ae`, H200 measurements and design alternatives (2026-11-21) |
| `notes/noc-and-design-space-figures.md` | Figure specifications for the same revision |
| `notes/noc-model-design.md` | November 21 network proposal, including experimental four-group shapes. The checked-in `h200g2` has two groups sharing one L2 with fixed slice-to-channel routing. |
| `notes/noc-design-verification.md` | November 21 review of the network proposal and its prototype |
| `notes/gpc-limit-design.md` | Is there a hardware proposal in the GPC limit? (no, not on its own) |
| `notes/smem-bypass-design.md` | Is feeding the tensor core without shared memory worth it for decode? (not a proposal on its own) |
| `notes/sm-sharing-design-space.md` | Can an SM be shared between a memory-bound and a compute-bound job without starving the memory job? |
| `notes/sm-sharing-figures.md` | Figure specifications for the note above |
| `notes/framing-critique.md` | Reviewer-style critique of the research framing (verdict: revise) |
| `notes/ice-cluster.md` | ICE setup and cross-cluster validation recorded on 2026-11-21 |
| `notes/simx-perf.md` | SimX wall-clock optimisation with bit-identical cycle counts (in progress) |
| `notes/sm-rate.md` | Why one simulated SM moves memory at half the H200 rate: shared-memory stores, the DXA engine's port and issue loop, plain loads like for like (running log, interim) |
| `notes/h200-wgmma-width.md` | Real H200: tensor-core throughput against wgmma tile width and number of issuers; the roof is 4,096 FLOPs per actual SM clock |
| `notes/*.patch` | Patches as produced by the investigations (most are already commits on this branch; `dxa_mc_parity.patch`, `warp_rate.patch`, `noc_model.patch`, `ld_calib.patch`, `wrr_fetch_ahead_rtl_wip.patch` are not; the per-warp rate work is on branch `feature/warp-rate`) |
| `notes/noc_collect.py` | Result collection for the network-model runs |
| `pr/notes/` | Archived upstream PR drafts. `INDEX.md` records their state when the effort ended on 2026-11-21. |
| `pr/scripts/` | Run scripts of that effort |
| `ice/` | Scripts for running SimX points on the ICE cluster |
| `scripts/run_point.sbatch` | One simulator data point: configure, build and run in a node-local tree |
| `scripts/*.py`, `scripts/wait_results.sh` | Result collection |
| `slurm/*_names.txt` | Run names of each experiment batch |
| `results/wl_pf2_table.txt` | `h200s` before/after table for the lane-dispatch and front-end knobs (277 points, SimX, one core) |
| `results/<name>/` | Raw output of each run: `meta.txt` (source, config, arguments), `run.log`, `build.log`, DRAM stats. Files over 5 MB (two instruction traces) and the compiled build stages under `perf_*/stage_*` are left out |
| `gpu/` | Real-GPU measurement sources and scripts (CUDA, cuBLAS, CUTLASS, PyTorch); compiled binaries, address lists and latency samples are left out |
| `results_gpu/` | Real-GPU raw output (`h200_gng_*` go/no-go, `h200_bys_*` bystander, `h200_warprate_nottaken.txt` branch cost); per-slot `*.util` samples are left out |

Paths inside the scripts are those of the cluster the study ran on.
