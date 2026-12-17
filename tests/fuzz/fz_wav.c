#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "wav.h"
int LLVMFuzzerTestOneInput(const uint8_t *d, size_t n)
{
    char path[64]; snprintf(path, sizeof path, "/tmp/fzw_%d.wav", getpid());
    FILE *f = fopen(path, "wb"); fwrite(d, 1, n, f); fclose(f);
    uint32_t b, r; wav_probe(path, &b, &r);
    WavSample s = {0};
    if (wav_load(path, 4u << 20, &s) == WAV_OK) free(s.data);
    return 0;
}
