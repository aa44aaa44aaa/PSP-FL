#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "project.h"
#include "engine.h"
#include "midi.h"
int LLVMFuzzerTestOneInput(const uint8_t *d, size_t n)
{
    static Project p;
    if (n < 8) { project_deserialize(&p, d, (uint32_t)n); return 0; }
    uint8_t *b = malloc(n);
    memcpy(b, d, n);
    uint32_t c = project_crc32(b, (uint32_t)n - 4);
    b[n - 4] = c; b[n - 3] = c >> 8; b[n - 2] = c >> 16; b[n - 1] = c >> 24;
    if (project_deserialize(&p, b, (uint32_t)n) == PRJ_OK) {
        engine_rebuild_cache(&p);
        static uint8_t out[1 << 20];
        project_serialize(&p, out, sizeof out);
        for (int k = 0; k < 4; k++) { uint32_t len; uint8_t *m = midi_export(&p, k, &len); free(m); }
        engine_song_bars(&p);
    }
    free(b);
    return 0;
}
