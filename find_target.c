#include <stdio.h>
#include "md5.h"

int main() {
    uint8_t input[] = "abc";
    uint32_t result[4];
    md5_compute(input, 3, result);
    printf("Target MD5 for 'abc':\n");
    for(int i=0; i<4; i++) {
        printf("%08x", result[i]);
    }
    printf("\nIn bytes (hex string format):\n");
    for(int i=0; i<4; i++) {
        uint32_t val = result[i];
        printf("%02x%02x%02x%02x", val & 0xff, (val>>8)&0xff, (val>>16)&0xff, (val>>24)&0xff);
    }
    printf("\nUint32 values: 0x%08x, 0x%08x, 0x%08x, 0x%08x\n", result[0], result[1], result[2], result[3]);
    return 0;
}
