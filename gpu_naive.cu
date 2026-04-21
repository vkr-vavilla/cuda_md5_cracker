#include <stdio.h>
#include <cuda_runtime.h>
#include <stdint.h>
#include "md5.h"

__device__ const char dev_charset[] = "abcdefghijklmnopqrstuvwxyz0123456789";

// unrank function to map 1D index to a string
__device__ void get_password(uint64_t id, uint8_t *pwd, int *length) {
    // number of combinations for lengths 0 to 5
    uint64_t sizes[6] = {0, 36, 1296, 46656, 1679616, 60466176};
    uint64_t sum = 0;
    
    for (int l = 1; l <= 5; l++) {
        if (id < sum + sizes[l]) {
            *length = l;
            uint64_t offset = id - sum;
            for (int i = l - 1; i >= 0; i--) {
                pwd[i] = dev_charset[offset % 36];
                offset /= 36;
            }
            return;
        }
        sum += sizes[l];
    }
}

__global__ void naive_crack(uint32_t t0, uint32_t t1, uint32_t t2, uint32_t t3, 
                            uint32_t *done, char *answer, uint64_t max_iters) {
    uint64_t tid = (uint64_t)blockIdx.x * blockDim.x + threadIdx.x;
    if (tid >= max_iters) return;

    uint8_t attempt[6];
    int len;
    get_password(tid, attempt, &len);

    uint32_t hash[4];
    md5_compute(attempt, len, hash);

    // check if it matches target
    if (hash[0] == t0 && hash[1] == t1 && hash[2] == t2 && hash[3] == t3) {
        atomicExch(done, 1); // signal that we found it
        for (int i = 0; i < len; i++) answer[i] = (char)attempt[i];
        answer[len] = '\0';
    }
}

int main() {
    uint32_t target[4] = {0x98500190, 0xb04fd23c, 0x7d3f96d6, 0x727fe128};
    // 36^1 + 36^2 + 36^3 + 36^4 + 36^5
    uint64_t total_pwds = 36ULL + 1296ULL + 46656ULL + 1679616ULL + 60466176ULL;

    printf("Starting Naive GPU cracker...\n");

    uint32_t *d_done;
    char *d_ans;
    cudaMalloc(&d_done, sizeof(uint32_t));
    cudaMalloc(&d_ans, 16);
    cudaMemset(d_done, 0, sizeof(uint32_t));

    int block_sz = 256;
    uint32_t grid_sz = (total_pwds + block_sz - 1) / block_sz;

    cudaEvent_t start, stop;
    cudaEventCreate(&start);
    cudaEventCreate(&stop);

    cudaEventRecord(start);
    naive_crack<<<grid_sz, block_sz>>>(target[0], target[1], target[2], target[3], 
                                       d_done, d_ans, total_pwds);
    cudaEventRecord(stop);
    cudaEventSynchronize(stop);

    float ms = 0;
    cudaEventElapsedTime(&ms, start, stop);
    double secs = ms / 1000.0;

    uint32_t found_it;
    char ans[16];
    cudaMemcpy(&found_it, d_done, sizeof(uint32_t), cudaMemcpyDeviceToHost);
    cudaMemcpy(ans, d_ans, 16, cudaMemcpyDeviceToHost);

    if (found_it) {
        printf("Got it! Password: %s\n", ans);
    } else {
        printf("Password not found :(\n");
    }

    printf("Candidates checked: %lu\n", total_pwds);
    printf("Time: %.4f s\n", secs);
    printf("Throughput: %.2f hashes/s\n", total_pwds / secs);

    cudaFree(d_done);
    cudaFree(d_ans);
    cudaEventDestroy(start);
    cudaEventDestroy(stop);

    return 0;
}
