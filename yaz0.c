// Descompressor Yaz0 (formato de compressao LZ simples documentado publicamente).
#include "yaz0.h"
#include <string.h>

static u32 be32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }

int yaz0_size(const u8 *src, u32 src_len)
{
    if (src_len < 16 || memcmp(src, "Yaz0", 4) != 0) return -1;
    return (int)be32(src + 4);
}

int yaz0_decompress(const u8 *src, u32 src_len, u8 *dst, u32 dst_len)
{
    int sz = yaz0_size(src, src_len);
    if (sz < 0) return -1;
    u32 out = (u32)sz;
    if (out > dst_len) return -2;

    u32 si = 16, di = 0;
    while (di < out) {
        if (si >= src_len) return -3;
        u8 code = src[si++];
        for (int bit = 0; bit < 8 && di < out; bit++, code <<= 1) {
            if (code & 0x80) {                      // byte literal
                if (si >= src_len) return -3;
                dst[di++] = src[si++];
            } else {                                // copia de trecho anterior
                if (si + 1 >= src_len) return -3;
                u8 b1 = src[si++], b2 = src[si++];
                u32 dist = (((b1 & 0x0F) << 8) | b2) + 1;
                u32 n = b1 >> 4;
                if (n == 0) {
                    if (si >= src_len) return -3;
                    n = src[si++] + 0x12;
                } else {
                    n += 2;
                }
                if (dist > di) return -4;
                for (u32 k = 0; k < n && di < out; k++, di++) dst[di] = dst[di - dist];
            }
        }
    }
    return (int)out;
}
