#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
int LLVMFuzzerTestOneInput(const uint8_t *d, size_t n);
static uint8_t *seeds[64]; static size_t slen[64]; static int ns;
static uint32_t rs = 1;
static uint32_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
int main(int argc, char **argv)
{
    long iters = atol(argv[1]); rs = (uint32_t)atol(argv[2]) | 1;
    for (int i = 3; i < argc && ns < 64; i++) {
        FILE *f = fopen(argv[i], "rb"); if (!f) continue;
        fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
        if (n > 300000) n = 300000;
        seeds[ns] = malloc(n + 1); slen[ns] = fread(seeds[ns], 1, n, f); fclose(f); ns++;
    }
    static const uint32_t magic[] = { 0, 1, 0x7F, 0x80, 0xFF, 0x7FFF, 0x8000, 0xFFFF, 0x7FFFFFFF, 0x80000000u, 0xFFFFFFFFu, 2, 3, 16, 255, 256 };
    static uint8_t buf[400000];
    for (long it = 0; it < iters; it++) {
        int s = rnd() % ns; size_t n = slen[s]; memcpy(buf, seeds[s], n);
        int muts = 1 + rnd() % 8;
        for (int m = 0; m < muts && n; m++) {
            size_t p = rnd() % n;
            switch (rnd() % 6) {
            case 0: buf[p] ^= 1 << (rnd() % 8); break;
            case 1: buf[p] = rnd(); break;
            case 2: if (p + 4 <= n) { uint32_t v = magic[rnd() % 16]; memcpy(buf + p, &v, 4); } break;
            case 3: if (p + 2 <= n) { uint16_t v = magic[rnd() % 16]; memcpy(buf + p, &v, 2); } break;
            case 4: n = p + 1; break;
            case 5: { size_t q = rnd() % n, l = rnd() % 64; if (q + l <= n && p + l <= 399000) memmove(buf + p, buf + q, l); } break;
            }
        }
        LLVMFuzzerTestOneInput(buf, n);
    }
    printf("done %ld\n", iters);
    return 0;
}
