#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include "md5.h"

// alphabet to check
const char charset[] = "abcdefghijklmnopqrstuvwxyz0123456789";
#define C_LEN 36

// target hash we want to crack - hardcoded to "abc" for now
// 900150983cd24fb0d6963f7d28e17f72
const uint32_t target_hash[4] = {0x98500190, 0xb04fd23c, 0x7d3f96d6, 0x727fe128};

int main() {
    printf("Starting CPU cracker...\n");
    printf("Target is: 900150983cd24fb0d6963f7d28e17f72 (abc)\n");

    struct timespec start_time, end_time;
    clock_gettime(CLOCK_MONOTONIC, &start_time);

    uint64_t hashes_computed = 0;
    char secret[6] = {0};
    int cracked = 0;

    // test lengths 1 through 5
    for (int L = 1; L <= 5 && !cracked; L++) {
        int idx[5] = {0}; // position in charset for each char
        
        while (!cracked) {
            uint8_t curr_pwd[5];
            for (int i = 0; i < L; i++) curr_pwd[i] = charset[idx[i]];

            uint32_t h[4];
            md5_compute(curr_pwd, L, h);
            hashes_computed++;

            // did we get it?
            if (h[0] == target_hash[0] && h[1] == target_hash[1] && 
                h[2] == target_hash[2] && h[3] == target_hash[3]) {
                memcpy(secret, curr_pwd, L);
                secret[L] = '\0';
                cracked = 1;
                break;
            }

            // advance to next string in charset
            int p = L - 1;
            while (p >= 0) {
                idx[p]++;
                if (idx[p] < C_LEN) break;
                idx[p] = 0;
                p--;
            }
            if (p < 0) break; // done with this length
        }
    }

    clock_gettime(CLOCK_MONOTONIC, &end_time);
    double secs = (end_time.tv_sec - start_time.tv_sec) + (end_time.tv_nsec - start_time.tv_nsec) / 1e9;

    if (cracked) {
        printf("CRACKED IT! Password: %s\n", secret);
    } else {
        printf("Rip, password not found.\n");
    }

    printf("Hashes checked: %lu\n", hashes_computed);
    printf("Time: %.4f s\n", secs);
    printf("Throughput: %.2f hashes/s\n", hashes_computed / secs);

    return 0;
}
