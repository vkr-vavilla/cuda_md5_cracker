#ifndef MD5_COMMON_H
#define MD5_COMMON_H

#include <stdint.h>

#ifdef __CUDACC__
#define HOST_DEVICE __host__ __device__
#else
#define HOST_DEVICE
#endif

// standard MD5 mangling functions
#define MD5_F_FUNC(x, y, z) (((x) & (y)) | ((~x) & (z)))
#define MD5_G_FUNC(x, y, z) (((x) & (z)) | ((y) & (~z)))
#define MD5_H_FUNC(x, y, z) ((x) ^ (y) ^ (z))
#define MD5_I_FUNC(x, y, z) ((y) ^ ((x) | (~z)))

#define ROT_L(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

// macros for the rounds. gotta love C sometimes.
#define MD5_FF(a, b, c, d, x, s, ac) { \
    (a) += MD5_F_FUNC ((b), (c), (d)) + (x) + (uint32_t)(ac); \
    (a) = ROT_L ((a), (s)); \
    (a) += (b); \
}
#define MD5_GG(a, b, c, d, x, s, ac) { \
    (a) += MD5_G_FUNC ((b), (c), (d)) + (x) + (uint32_t)(ac); \
    (a) = ROT_L ((a), (s)); \
    (a) += (b); \
}
#define MD5_HH(a, b, c, d, x, s, ac) { \
    (a) += MD5_H_FUNC ((b), (c), (d)) + (x) + (uint32_t)(ac); \
    (a) = ROT_L ((a), (s)); \
    (a) += (b); \
}
#define MD5_II(a, b, c, d, x, s, ac) { \
    (a) += MD5_I_FUNC ((b), (c), (d)) + (x) + (uint32_t)(ac); \
    (a) = ROT_L ((a), (s)); \
    (a) += (b); \
}

// actually does the math
HOST_DEVICE static inline void md5_compute(const uint8_t *in, uint32_t len, uint32_t *out) {
    // magic init constants
    uint32_t a0 = 0x67452301;
    uint32_t b0 = 0xefcdab89;
    uint32_t c0 = 0x98badcfe;
    uint32_t d0 = 0x10325476;

    uint32_t a = a0;
    uint32_t b = b0;
    uint32_t c = c0;
    uint32_t d = d0;

    // chunk logic for single block (since passwords are short anyway)
    uint32_t w[16] = {0};
    for (uint32_t i = 0; i < len; i++) {
        w[i >> 2] |= (uint32_t)in[i] << ((i & 3) << 3);
    }
    
    // append that 1 bit (0x80)
    w[len >> 2] |= (uint32_t)0x80 << ((len & 3) << 3);
    
    // append length in bits at the very end
    w[14] = len << 3;

    // ----- Round 1 -----
    MD5_FF(a, b, c, d, w[ 0],  7, 0xd76aa478);
    MD5_FF(d, a, b, c, w[ 1], 12, 0xe8c7b756);
    MD5_FF(c, d, a, b, w[ 2], 17, 0x242070db);
    MD5_FF(b, c, d, a, w[ 3], 22, 0xc1bdceee);
    MD5_FF(a, b, c, d, w[ 4],  7, 0xf57c0faf);
    MD5_FF(d, a, b, c, w[ 5], 12, 0x4787c62a);
    MD5_FF(c, d, a, b, w[ 6], 17, 0xa8304613);
    MD5_FF(b, c, d, a, w[ 7], 22, 0xfd469501);
    MD5_FF(a, b, c, d, w[ 8],  7, 0x698098d8);
    MD5_FF(d, a, b, c, w[ 9], 12, 0x8b44f7af);
    MD5_FF(c, d, a, b, w[10], 17, 0xffff5bb1);
    MD5_FF(b, c, d, a, w[11], 22, 0x895cd7be);
    MD5_FF(a, b, c, d, w[12],  7, 0x6b901122);
    MD5_FF(d, a, b, c, w[13], 12, 0xfd987193);
    MD5_FF(c, d, a, b, w[14], 17, 0xa679438e);
    MD5_FF(b, c, d, a, w[15], 22, 0x49b40821);

    // ----- Round 2 -----
    MD5_GG(a, b, c, d, w[ 1],  5, 0xf61e2562);
    MD5_GG(d, a, b, c, w[ 6],  9, 0xc040b340);
    MD5_GG(c, d, a, b, w[11], 14, 0x265e5a51);
    MD5_GG(b, c, d, a, w[ 0], 20, 0xe9b6c7aa);
    MD5_GG(a, b, c, d, w[ 5],  5, 0xd62f105d);
    MD5_GG(d, a, b, c, w[10],  9, 0x02441453);
    MD5_GG(c, d, a, b, w[15], 14, 0xd8a1e681);
    MD5_GG(b, c, d, a, w[ 4], 20, 0xe7d3fbc8);
    MD5_GG(a, b, c, d, w[ 9],  5, 0x21e1cde6);
    MD5_GG(d, a, b, c, w[14],  9, 0xc33707d6);
    MD5_GG(c, d, a, b, w[ 3], 14, 0xf4d50d87);
    MD5_GG(b, c, d, a, w[ 8], 20, 0x455a14ed);
    MD5_GG(a, b, c, d, w[13],  5, 0xa9e3e905);
    MD5_GG(d, a, b, c, w[ 2],  9, 0xfcefa3f8);
    MD5_GG(c, d, a, b, w[ 7], 14, 0x676f02d9);
    MD5_GG(b, c, d, a, w[12], 20, 0x8d2a4c8a);

    // ----- Round 3 -----
    MD5_HH(a, b, c, d, w[ 5],  4, 0xfffa3942);
    MD5_HH(d, a, b, c, w[ 8], 11, 0x8771f681);
    MD5_HH(c, d, a, b, w[11], 16, 0x6d9d6122);
    MD5_HH(b, c, d, a, w[14], 23, 0xfde5380c);
    MD5_HH(a, b, c, d, w[ 1],  4, 0xa4beea44);
    MD5_HH(d, a, b, c, w[ 4], 11, 0x4bdecfa9);
    MD5_HH(c, d, a, b, w[ 7], 16, 0xf6bb4b60);
    MD5_HH(b, c, d, a, w[10], 23, 0xbebfbc70);
    MD5_HH(a, b, c, d, w[13],  4, 0x289b7ec6);
    MD5_HH(d, a, b, c, w[ 0], 11, 0xeaa127fa);
    MD5_HH(c, d, a, b, w[ 3], 16, 0xd4ef3085);
    MD5_HH(b, c, d, a, w[ 6], 23, 0x04881d05);
    MD5_HH(a, b, c, d, w[ 9],  4, 0xd9d4d039);
    MD5_HH(d, a, b, c, w[12], 11, 0xe6db99e5);
    MD5_HH(c, d, a, b, w[15], 16, 0x1fa27cf8);
    MD5_HH(b, c, d, a, w[ 2], 23, 0xc4ac5665);

    // ----- Round 4 -----
    MD5_II(a, b, c, d, w[ 0],  6, 0xf4292244);
    MD5_II(d, a, b, c, w[ 7], 10, 0x432aff97);
    MD5_II(c, d, a, b, w[14], 15, 0xab9423a7);
    MD5_II(b, c, d, a, w[ 5], 21, 0xfc93a039);
    MD5_II(a, b, c, d, w[12],  6, 0x655b59c3);
    MD5_II(d, a, b, c, w[ 3], 10, 0x8f0ccc92);
    MD5_II(c, d, a, b, w[10], 15, 0xffeff47d);
    MD5_II(b, c, d, a, w[ 1], 21, 0x85845dd1);
    MD5_II(a, b, c, d, w[ 8],  6, 0x6fa87e4f);
    MD5_II(d, a, b, c, w[15], 10, 0xfe2ce6e0);
    MD5_II(c, d, a, b, w[ 6], 15, 0xa3014314);
    MD5_II(b, c, d, a, w[13], 21, 0x4e0811a1);
    MD5_II(a, b, c, d, w[ 4],  6, 0xf7537e82);
    MD5_II(d, a, b, c, w[11], 10, 0xbd3af235);
    MD5_II(c, d, a, b, w[ 2], 15, 0x2ad7d2bb);
    MD5_II(b, c, d, a, w[ 9], 21, 0xeb86d391);

    // save back to array
    out[0] = a + a0;
    out[1] = b + b0;
    out[2] = c + c0;
    out[3] = d + d0;
}

#endif
