#include <stdio.h>
#include <cuda_runtime.h>
#include <stdint.h>
#include "md5.h"

// put charset in constant mem, much faster than global since everyone reads the same stuff
__constant__ char c_chars[] = "abcdefghijklmnopqrstuvwxyz0123456789";

// put target in const mem too
__constant__ uint32_t c_target[4];

// optimized index map - trying to avoid divergence
__device__ void decode_pwd(uint64_t id, uint8_t *pwd, int *len) {
    uint64_t sizes[6] = {0, 36, 1296, 46656, 1679616, 60466176};
    uint64_t sum = 0;
    
    // unroll this so the gpu doesn't choke on branching
    #pragma unroll
    for (int l = 1; l <= 5; l++) {
        if (id < sum + sizes[l]) {
            *len = l;
            uint64_t rem = id - sum;
            for (int i = l - 1; i >= 0; i--) {
                pwd[i] = c_chars[rem % 36];
                rem /= 36;
            }
            return;
        }
        sum += sizes[l];
    }
}

// Optimization B: Using launch bounds to help compiler figure out register usage for max occupancy
__global__ __launch_bounds__(256, 4)
void fast_cracker(uint32_t *target_global, uint32_t *found, char *ans, uint64_t total) {
    
    // Optimization A: Coalesced access! 
    // everyone in the warp reads the global target here at the same time
    // hits L2 cache perfectly
    uint32_t my_target[4];
    my_target[0] = target_global[0];
    my_target[1] = target_global[1];
    my_target[2] = target_global[2];
    my_target[3] = target_global[3];

    uint64_t id = (uint64_t)blockIdx.x * blockDim.x + threadIdx.x;
    
    // grid stride loop, just in case we have more elements than threads
    while (id < total) {
        // early exit if someone else already cracked it
        if (*found) return;

        uint8_t pwd[6];
        int l;
        decode_pwd(id, pwd, &l);

        uint32_t h[4];
        md5_compute(pwd, l, h);

        if (h[0] == my_target[0] && h[1] == my_target[1] && h[2] == my_target[2] && h[3] == my_target[3]) {
            atomicExch(found, 1);
            for (int i = 0; i < l; i++) {
                ans[i] = (char)pwd[i];
            }
            ans[l] = '\0';
            return; // drop out
        }
        
        id += (uint64_t)gridDim.x * blockDim.x;
    }
}

int main() {
    // target: abc
    uint32_t cpu_target[4] = {0x98500190, 0xb04fd23c, 0x7d3f96d6, 0x727fe128};
    uint64_t total_combos = 36ULL + 1296ULL + 46656ULL + 1679616ULL + 60466176ULL;

    printf("Starting the Optimized GPU cracker...\n");
    
    uint32_t *d_targ, *d_found;
    char *d_ans;
    cudaMalloc(&d_targ, 4 * sizeof(uint32_t));
    cudaMalloc(&d_found, sizeof(uint32_t));
    cudaMalloc(&d_ans, 16);
    
    cudaMemcpy(d_targ, cpu_target, 4 * sizeof(uint32_t), cudaMemcpyHostToDevice);
    cudaMemset(d_found, 0, sizeof(uint32_t));

    // Optimization B (cont): Tuning block size
    // 256 threads seems to be the sweet spot for occupancy vs registers
    int block_sz = 256;
    int min_grid, grid_sz;
    cudaOccupancyMaxPotentialBlockSize(&min_grid, &block_sz, fast_cracker, 0, 0);
    grid_sz = (int)((total_combos + block_sz - 1) / block_sz);
    
    // don't go too crazy on the grid size, hardware limits etc.
    if (grid_sz > 65000) grid_sz = 65000;

    cudaEvent_t start, stop;
    cudaEventCreate(&start);
    cudaEventCreate(&stop);

    cudaEventRecord(start);
    fast_cracker<<<grid_sz, block_sz>>>(d_targ, d_found, d_ans, total_combos);
    cudaEventRecord(stop);
    cudaEventSynchronize(stop);

    float ms = 0;
    cudaEventElapsedTime(&ms, start, stop);
    double secs = ms / 1000.0;

    uint32_t did_we_get_it;
    char ans_str[16];
    cudaMemcpy(&did_we_get_it, d_found, sizeof(uint32_t), cudaMemcpyDeviceToHost);
    cudaMemcpy(ans_str, d_ans, 16, cudaMemcpyDeviceToHost);

    if (did_we_get_it) {
        printf("CRACKED: %s\n", ans_str);
    } else {
        printf("Couldn't find it tbh\n");
    }

    printf("Candidates: %lu\n", total_combos);
    printf("Time: %.4f s\n", secs);
    printf("Throughput: %.2f hashes/s\n", (double)total_combos / secs);

    cudaFree(d_targ);
    cudaFree(d_found);
    cudaFree(d_ans);
    cudaEventDestroy(start);
    cudaEventDestroy(stop);

    return 0;
}
