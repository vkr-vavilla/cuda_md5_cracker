#include <stdio.h>
#include <math.h>
#include <stdint.h>

int main() {
    uint32_t t[64];
    for (int i = 0; i < 64; i++) {
        t[i] = (uint32_t)(4294967296.0 * fabs(sin(i + 1)));
    }

    int s[] = {
        7, 12, 17, 22,  7, 12, 17, 22,  7, 12, 17, 22,  7, 12, 17, 22,
        5,  9, 14, 20,  5,  9, 14, 20,  5,  9, 14, 20,  5,  9, 14, 20,
        4, 11, 16, 23,  4, 11, 16, 23,  4, 11, 16, 23,  4, 11, 16, 23,
        6, 10, 15, 21,  6, 10, 15, 21,  6, 10, 15, 21,  6, 10, 15, 21
    };

    const char *vars[] = {"a", "d", "c", "b"};

    printf("// Round 1\n");
    for (int i = 0; i < 16; i++) {
        printf("MD5_FF(%s, %s, %s, %s, x[%2d], %2d, 0x%08x);\n", vars[i%4], vars[(i+3)%4], vars[(i+2)%4], vars[(i+1)%4], i, s[i], t[i]);
    }

    printf("\n// Round 2\n");
    for (int i = 0; i < 16; i++) {
        int g = (5 * i + 1) % 16;
        printf("MD5_GG(%s, %s, %s, %s, x[%2d], %2d, 0x%08x);\n", vars[i%4], vars[(i+3)%4], vars[(i+2)%4], vars[(i+1)%4], g, s[16+i], t[16+i]);
    }

    printf("\n// Round 3\n");
    for (int i = 0; i < 16; i++) {
        int g = (3 * i + 5) % 16;
        printf("MD5_HH(%s, %s, %s, %s, x[%2d], %2d, 0x%08x);\n", vars[i%4], vars[(i+3)%4], vars[(i+2)%4], vars[(i+1)%4], g, s[32+i], t[32+i]);
    }

    printf("\n// Round 4\n");
    for (int i = 0; i < 16; i++) {
        int g = (7 * i) % 16;
        printf("MD5_II(%s, %s, %s, %s, x[%2d], %2d, 0x%08x);\n", vars[i%4], vars[(i+3)%4], vars[(i+2)%4], vars[(i+1)%4], g, s[48+i], t[48+i]);
    }

    return 0;
}
