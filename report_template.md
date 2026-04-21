# MD5 Bracker Perf Report

## Intro
Built an MD5 password brute forcer in C and CUDA. Wanted to compare a standard CPU version to a naive GPU kernel and finally an optimized version. Target was finding a 5-char alphanumeric password.

## CPU Baseline
- **How it works:** Just nested loops iterating over characters and computing MD5 in pure C.
- **Throughput:** [put hashes/sec here]
- **Time:** [put time here]

## Naive GPU
- **How it works:** Basic CUDA kernel where 1 thread = 1 password to test. Super straightforward mapping.
- **Throughput:** [put hashes/sec here]
- **Speedup vs CPU:** [put speedup here]

## Optimization 1: Coalesced Mem Access
- **What I did:** Made sure all threads in a warp can read the target hash from global memory in one big chunk. I also threw the charset into constant memory since it never changes and constant memory broadcasts are insanely fast.
- **Impact:** [put what happened here]

## Optimization 2: Block Size Tuning
- **What I did:** Checked CUDA occupancy stuff and figured out 256 threads per block gives me the best balance of registers and active warps.
- **Impact:** [put what happened here]

## Speedup Comparison
| Version | Throughput (H/s) | Speedup (vs CPU) |
|---|---|---|
| CPU Baseline | | 1.00x |
| Naive GPU | | |
| Optimized GPU | | |

## Security Note / Why fast hashes are bad
MD5 is blazing fast on modern hardware. My GPU was hitting wild speeds, meaning if you use MD5 for passwords, anyone can just brute force short ones in milliseconds. It doesn't use salting by default (meaning rainbow tables will wreck it), and worst of all, there are collision attacks out there. TL;DR: use bcrypt or Argon2 so attackers have to actually suffer.
