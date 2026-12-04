# H200 model status

The December 3, 2026 baseline measures h200s at `c526b6228` and compares h200g2 at that revision with `48a009afb`. The only change between the two commits is the h200g2 group uplink width. The study checks whether requests make progress under contention and where backpressure limits throughput. Measured differences from hardware and between simulators are reported as observed. [한국어](h200-model-status.ko.md)

## Cycle counts and off-chip bandwidth

Both profiles use RV64, Ramulator and `VORTEX_VM_MEGAPAGE_HEAP=1`. Export `PROFILE=h200s` or `PROFILE=h200g2` before running `configure`, and use the same profile to build the kernel and simulator. To reproduce the one-SM h200s configuration with `ci/blackbox.sh`, pass `--profile=h200s --cores=1`. This overrides the default 22 SMs and retains the profile’s single HBM3e stack. The h200g2 runs use the full 32-SM model with two groups of 16, one shared L2 and 32 slice–channel pairs across two stacks. Each group's uplink has 32 lanes at `c526b6228` and 16 at `48a009afb`. [h200s profile](../../profiles/h200s.json) · [h200g2 profile](../../profiles/h200g2.json)

Cycles are the final device `PERF` count (maximum over cores). The gap is `100 × (rtlsim − SimX) / rtlsim`. A positive value means SimX took fewer cycles. A dash marks a measurement outside this run. The two simulator columns at `c526b6228` supply the h200s comparison. The DXA copy uses performance class 16 and the other workloads use class 7.

| Profile · SMs | Workload | rtlsim cycles<br>`c526b6228` | SimX cycles<br>`c526b6228` | SimX cycles<br>`48a009afb` | h200s gap | Read / total GB/s<br>32 lanes | Read / total GB/s<br>16 lanes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| h200s · 1 | `fetch_squash -w2 -i8` | 10,067 | 10,036 | — | +0.31% | — | — |
| h200s · 1 | `warp_rate -k0 -w1 -i64` | — | 113,403 | — | — | — | — |
| h200s · 1 | `tmem_roof -n512 -i8` | — | 61,557 | — | — | — | — |
| h200s · 1 | `bwstream -n2048 -u4 -b32` | — | 394,320 | — | — | — | — |
| h200s · 1 | `war_order -n65536` | — | 313,026 | — | — | — | — |
| h200s · 1 | `ldstream -t2048 -b8 -u8 -m16 -a -l` | 170,906 | 171,913 | — | -0.59% | — | — |
| h200s · 1 | `ldstream -t2048 -b8 -u8 -m16 -a` | — | 314,319 | — | — | — | — |
| h200s · 1 | `smem_rate -k14 -w64 -i16` | — | 139,539 | — | — | — | — |
| h200s · 1 | `smem_rate -k13 -w64 -i16` | — | 139,649 | — | — | — | — |
| h200s · 1 | `smem_rate -k22 -w64 -i16 -f150` | 140,237 | 140,347 | — | -0.08% | — | — |
| h200s · 1 | `lmem_access -n16` | — | 7,431,696 | — | — | — | — |
| h200s · 1 | `gemm_block -m16 -n1024 -k4096 -s1` | 472,397 | 470,204 | — | +0.46% | — | — |
| h200s · 1 | `gemm_tmem_decode -m16 -n8192 -k4096` | — | 1,154,718 | — | — | — | — |
| h200s · 1 | `bwstream_dxa -e4096 -n256 -d2 -c0` | — | 303,533 | — | — | — | — |
| h200s · 1 | `bwstream_dxa -e4096 -n256 -d4 -c0` | — | 135,981 | — | — | — | — |
| h200s · 1 | `bwstream_dxa -e4096 -n32 -d2 -c0` | 42,811 | 40,609 | — | +5.14% | — | — |
| h200g2 · 1 (stock) | `ldstream -t2048 -b8 -u8 -m16 -a -l -g1` | — | 167,279 | 171,684 | — | 199.90 / 201.57 | 194.84 / 196.54 |
| h200g2 · 8 (stock / packed) | `ldstream -t2048 -b8 -u8 -m16 -a -l -g8` | — | 226,325 | 241,654 | — | 1,191.43 / 1,212.33 | 1,115.85 / 1,135.43 |
| h200g2 · 8 (spread) | `ldstream -t2048 -b8 -u8 -m16 -a -l -g8` | — | 215,299 | 220,017 | — | 1,252.44 / 1,274.42 | 1,225.59 / 1,247.09 |
| h200g2 · 16 (stock / packed) | `ldstream -t2048 -b8 -u8 -m16 -a -l -g16` | — | 433,285 | 446,877 | — | 1,244.71 / 1,266.42 | 1,206.84 / 1,227.89 |
| h200g2 · 16 (spread) | `ldstream -t2048 -b8 -u8 -m16 -a -l -g16` | — | 433,849 | 434,828 | — | 1,243.08 / 1,264.76 | 1,240.28 / 1,261.91 |
| h200g2 · 32 (stock) | `ldstream -t2048 -b8 -u8 -m16 -a -l -g32` | — | 845,465 | 855,942 | — | 1,275.91 / 1,298.15 | 1,260.27 / 1,282.23 |

All h200g2 rows use `ldstream -t2048 -b8 -u8 -m16 -a -l -gN`. Each of the N CTAs occupies one SM with 2,048 threads. The stock launch uses consecutive cores from 0. For 8 and 16 SMs this packs the CTAs in the first group. For the placement comparison, the host wrote the bitwise complement of the 32-bit active mask to `VX_DCR_KMU_CORE_DISABLE0` before launching the kernel at both revisions. Packed and stock runs matched in cycles and DRAM request counts. Spread used cores 0–3 and 16–19 at 8 SMs, or 0–7 and 16–23 at 16 SMs. Each selected core retired 250,196 instructions.

Read and total off-chip GB/s count device DRAM reads and reads plus writes, respectively, at 64 bytes per request and 1.98 GHz, divided by the same device cycle count. The byte counts agreed with the sum of the 32-byte Ramulator bursts across all 32 channels. [Load benchmark](../../tests/regression/ldstream/main.cpp) · [Earlier bandwidth sweep](noc-step2.md)

`gemm_block` was compiled with `-DMTILES=1 -DPROFILE_ENABLE` and `gemm_tmem_decode` with `-DKSTEPS=2 -DPIPE=6 -DXFER=8192`. The other runs used the study’s existing `-DVX_DBG_STALL_TIMEOUT=20000000` watchdog setting.

## Interpreting the measurements

Retired instruction counts matched on all five h200s comparisons. The largest cycle gap was the 32-tile DXA copy. It retired 9,394 instructions and took 2,202 more cycles in rtlsim (+5.14%). The lean load stream went the other way, taking 1,007 more cycles in SimX.

With 16 uplink lanes, spreading 8 SMs increased read bandwidth by 9.83% over packing them into one group. At 16 SMs the increase was 2.77%. The corresponding changes with 32 lanes were +5.12% and −0.13%. With all 32 SMs active, narrowing the uplink reduced read bandwidth from 1,275.91 to 1,260.27 GB/s (−1.23%).

On the physical H200, plain 16-byte loads delivered 239 GB/s on one SM. With eight SMs in four TPC pairs, the hardware measured 1,274.1 GB/s packed in one GPC and 1,893.1 GB/s spread across GPCs. The hardware rates count useful bytes in the timed memory interval, with two 1,024-thread CTAs per SM. The simulated stream uses 8-byte loads in one 2,048-thread CTA per SM and counts device DRAM requests over the full active interval. Placement, HBM stack count and L2 topology also differ. The profile models a shared L2. Cross-partition traffic is outside its scope. [H200 placement measurements, §C.1](tpc-placement-and-borrowing.md)

Each DXA transfer belongs to one worker, so the multi-transfer copy also measures how workers share the line paths. For co-run experiments, `gemm_block` assigns bandwidth and compute roles to CTAs by core ID within a single launch. [DXA measurements](tma-rate.md) · [GEMM kernel](../../tests/regression/gemm_block/kernel.cpp)

## Changes included in this baseline

Findings 72–77 cover the SimX L2 response stages, fair shared-TLB walk grants, the barrier drain through the final MMU and LSU handshakes, alternating L2 fills and lazy refetches, SimX cache queue boundaries, and the backpressure-aware DRAM adapter shared by both simulators. [Findings and verification](upstream-pr-candidates.md)
