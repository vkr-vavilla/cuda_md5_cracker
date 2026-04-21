# GPU-Accelerated MD5 Brute Force Cracker

## Project Overview
For this project, we built a brute-force MD5 password cracker to compare the performance difference between a sequential CPU implementation and parallel GPU implementations using CUDA. MD5 hashing is a computationally dense, repetitive algorithm where each guess is completely independent of the others. This makes it an ideal candidate for GPU acceleration, as we can map millions of candidate passwords to individual threads and compute their hashes simultaneously. 

We started with a pure C baseline, ported the logic to a naive CUDA kernel, and then applied specific optimizations—primarily improving memory access patterns and tuning block/thread occupancy—to see how much throughput we could squeeze out of the hardware.

## CPU Baseline
The CPU version serves as our performance baseline. It uses a standard single-threaded loop in C to iterate over all possible lowercase alphanumeric passwords (a-z, 0-9) up to 5 characters in length. A helper function unranks a numeric counter into a string, which is then fed into the MD5 hashing logic.

- **Throughput:** ~4.89 Million hashes/sec
- **Time Taken:** ~12.3 seconds

Because a CPU executes instructions sequentially, the throughput is bottlenecked by the sheer number of clock cycles required to perform the bitwise operations (rotations, XORs, additions) for each of the 60.4 million combinations.

## Naive GPU Implementation
For the first CUDA version, we took the most straightforward approach: 1 candidate password = 1 thread. Each thread takes its global thread ID, unranks it into the corresponding password string, computes the MD5 hash, and compares it to the target.

- **Throughput:** ~821.8 Million hashes/sec
- **Speedup vs. CPU:** ~167x

Running millions of threads in parallel gave a massive immediate speedup. However, this naive approach had major inefficiencies: threads were constantly reading from global memory (which has high latency) to fetch the character set, and the grid sizing wasn't optimized for the hardware's multiprocessors. 

## Optimized GPU Implementation
To push the throughput further, we implemented two key optimizations targeting memory bandwidth and compute utilization:

### 1. Memory Access Patterns (Constant Memory & Coalesced Reads)
In the naive kernel, every thread accessed the 36-character alphabet array and the target hash from global memory. We shifted the alphabet and the target hash into `__constant__` memory. Constant memory is aggressively cached, and since every thread in a warp accesses these values repeatedly and often simultaneously, the reads are "broadcast" to all threads in a single cycle. We also restructured the initial target hash read to ensure it's a single coalesced fetch into local registers.

### 2. Occupancy Tuning and Loop Unrolling
We needed to ensure that the GPU's streaming multiprocessors (SMs) were executing as much actual arithmetic as possible. 
- We used `__launch_bounds__(256, 4)` to hint to the compiler to limit register usage and optimize for a block size of 256 threads. This block size provides a solid balance, avoiding register spilling while keeping enough warps active to hide memory latency.
- We added `#pragma unroll` directives inside the unranking function and unrolled the 64 MD5 rounds in the header file. This significantly cuts down on loop overhead and branch instructions, keeping the GPU pipeline full.

- **Throughput:** ~82.5 Billion hashes/sec
- **Speedup vs. CPU:** ~16,845x 

These optimizations fully saturated the compute cores, turning an 12-second CPU task into a sub-millisecond GPU execution.

## Performance Comparison
Here is the final breakdown of the check rates across the three iterations, measured by cracking a sample hash:

| Implementation | Check Rate (Hashes/sec) | Speedup Factor |
| :--- | :--- | :--- |
| CPU Baseline | 4,898,878 | 1.00x |
| Naive CUDA | 821,802,232 | 167.75x |
| Optimized CUDA | 82,521,891,214 | 16,845.06x |

## Security Implications
The primary takeaway from this project is that fast, non-salted hashing algorithms like MD5 are fundamentally broken for password storage. 

If a single consumer-grade GPU can process over 82 billion MD5 hashes every second, cracking short or common passwords takes almost zero run-time. Furthermore, without a unique salt per user, attackers can precompute these hashes into massive lookup tables (rainbow tables) to bypass the computation entirely. To defend against hardware acceleration, modern applications must use computationally expensive and memory-hard algorithms (like bcrypt or Argon2). These functions intentionally require significantly more time and RAM to compute a single hash, effectively destroying the massive parallel advantage of a modern GPU.
