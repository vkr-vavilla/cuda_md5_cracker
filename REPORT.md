# GPU-Accelerated MD5 Brute Force Cracker with CUDA

## Introduction
The goal of this project was to explore how massive parallelism can be used to accelerate cryptanalytic tasks like brute-forcing password hashes. We chose the MD5 algorithm because it is purely computational and highly parallelizable—each candidate password can be hashed independently. We started with a standard C implementation on the CPU to establish a performance baseline, then moved to a naive CUDA implementation, and finally applied targeted optimizations to extract maximum performance from the GPU.

## CPU Baseline Results
Our baseline implementation uses a standard single-threaded C loop. It iterates through the lowercase alphanumeric search space (a-z, 0-9) for all possible passwords up to 5 characters in length.

- **Implementation Details:** A simple iterative unrank function converts a 1D counter to a string, then passes it to a compact MD5 function.
- **Throughput:** ~2.94 Million hashes/second
- **Time taken:** ~20.91 seconds (to check the full 62M candidate space)

The CPU is fundamentally limited here by its sequential nature, spending most of its time on bitwise rotations and additions in the MD5 rounds.

## Naive GPU Results
For the first GPU version, we mapped the search space directly to CUDA threads, where each thread was responsible for exactly one password.

- **Implementation Details:** Each thread computes its own string using the same unrank logic as the CPU and then executes the full MD5 transformation.
- **Throughput:** ~612.46 Million hashes/second
- **Observed Speedup:** ~208x compared to the CPU.

Running 62 million threads at once immediately gave us a massive boost, even without any CUDA-specific tuning.

## Optimization 1: Coalesced Global Memory Access & Constant Memory
In the naive version, the GPU was constantly fetching the character set from global memory, and threads were branching to read target hashes.

- **What we changed:** We moved the character set (`charset`) into `__constant__` memory. Unlike global memory, constant memory is cached and optimized for "broadcast" reads, where every thread in a warp reads the same value simultaneously. We also ensured that the target hash is read into registers once at the start of the kernel using a coalesced broadcast.
- **Impact:** This significantly reduced memory latency and kept the CUDA cores fed with data more consistently.

## Optimization 2: Loop Unrolling & Occupancy Tuning
For the final version, we focused on the instruction stream and hardware utilization.

- **What we changed:**
  1. **Loop Unrolling:** We used `#pragma unroll` and manually unrolled parts of the MD5 round logic to reduce branches and increment instructions.
  2. **Occupancy Tuning:** We used `__launch_bounds__` to tell the compiler exactly how many registers and threads to expect per block (256). This maximized the number of active warps that could be "in flight" on the GPU at once.
  3. **Grid-Stride Loops:** We implemented grid-stride loops to ensure the kernel could handle any input size efficiently, regardless of the physical limits of the GPU grid.
- **Impact:** These changes pushed the throughput to its theoretical limit, resulting in a massive jump over the naive implementation.

## Performance Summary Table

| Version | Throughput (hashes/s) | Speedup (vs CPU) |
| :--- | :--- | :--- |
| CPU Baseline | 2,941,542 | 1.00x |
| GPU Naive | 612,456,757 | 208.21x |
| GPU Optimized | 80,126,797,549 | 27,239.72x |

## Security Discussion
Our results demonstrate why MD5 is no longer considered secure for password storage. On a single mid-range GPU, we were able to process over **80 billion hashes per second**. 

In practice, this means:
1. **Short Passwords are Trivial:** A 5-character alphanumeric password can be cracked in less than a millisecond.
2. **Brute Force is Cheap:** Even 8-character passwords, which would take years on a CPU, can be cracked in hours or days on a GPU cluster.
3. **The Solution:** Systems must use "slow" hashing algorithms like **Argon2** or **bcrypt**. These are designed to use more memory and compute time per hash, making the throughput on GPUs much lower and thus making brute force economically and technically unfeasible.
